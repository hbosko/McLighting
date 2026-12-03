
#ifdef ENABLE_UDP

DiscoveredDevice discoveredDevices[MAX_DISCOVERED_DEVICES];
int discoveredDeviceCount = 0;
uint32_t lastUdpSendTime = 0;

const char* udp_mode_str() {
  switch (Udp_mode) {
    case UDP_MODE_OFF:       return "off";
    case UDP_MODE_LISTEN:    return "listen";
    case UDP_MODE_BROADCAST: return "broadcast";
    default:                 return "?";
  }
}

uint16_t udp_get_port()     { return udpPort; }
uint8_t  udp_get_mode()     { return Udp_mode; }
bool     udp_is_connected() { return udp_connected != 0; }

static void udp_bind() {
  udp.stop();
  if (Udp_mode == UDP_MODE_OFF) {
    udp_connected = 0;
    return;
  }
  if (!udp.begin(UDP_LOCAL_PORT)) {
    DEBUG_PRINTF_P("UDP bind %u failed\n", (unsigned)UDP_LOCAL_PORT);
    udp_connected = 0;
    return;
  }
  udp_connected   = 1;
  udp_last_ip     = WiFi.localIP();
  udp_last_beacon = millis();
  DEBUG_PRINTF_P("UDP listening on %u\n", (unsigned)UDP_LOCAL_PORT);
}

void udp_set_mode(uint8_t mode) {
  if (mode > UDP_MODE_BROADCAST) mode = UDP_MODE_OFF;
  Udp_mode = mode;
  
  WS2812FXStripSettings.udpMaster   = (Udp_mode == UDP_MODE_BROADCAST);
  WS2812FXStripSettings.udpReciever = (Udp_mode == UDP_MODE_LISTEN);
  
  udp_last_beacon = millis();
  if (mode == UDP_MODE_OFF) {
    udp.stop();
    udp_connected = 0;
  } else {
    udp_bind();
  }
}

static size_t udp_build_identity(char* out, size_t out_len) {
  const IPAddress ip = WiFi.localIP();
  const int n = snprintf(out, out_len, "WM!%s,%s,%s,%u.%u.%u.%u,%u,%s",
                         device_name, clean_board_name, FIRMWARE_VERSION,
                         (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3],
                         (unsigned)udpPort, udp_mode_str());
  return (n > 0 && (size_t)n < out_len) ? (size_t)n : 0;
}

static void udp_reply(const IPAddress& to, uint16_t to_port, const char* data, size_t len) {
  if (data == nullptr || len == 0) return;
  udp.beginPacket(to, to_port);
  udp.write((const uint8_t*)data, len);
  udp.endPacket();
}

void discoverSameModules() {
  char pingMsg[64];
  snprintf(pingMsg, sizeof(pingMsg), "PING|%s", MODULE_TYPE(conf_type));
  udp_reply(IPAddress(255, 255, 255, 255), UDP_LOCAL_PORT, pingMsg, strlen(pingMsg));
}

void udp_handle_packet(const char* packet, size_t len, const IPAddress& from, uint16_t from_port) {
  if (len == 0) return;

  if (strncmp(packet, "WM?", 3) == 0 || strncmp(packet, "WM:GET", 6) == 0) {
    char out[160];
    const size_t n = udp_build_identity(out, sizeof(out));
    udp_reply(from, from_port, out, n);
    return;
  }
  if (strncmp(packet, "WM:MODE=", 8) == 0) {
    udp_set_mode((uint8_t)atoi(packet + 8));
    udp_reply(from, from_port, "WM:OK", 5);
    return;
  }
  if (strncmp(packet, "WM:INFO", 7) == 0) {
    static char info[UDP_MAX_PACKET];
    const size_t n = ESPinfo_json(info, sizeof(info));
    udp_reply(from, from_port, info, n);
    return;
  }

  if (strncmp(packet, "PING|", 5) == 0) {
    const char* searchedType = packet + 5;
    if (strcmp(searchedType, MODULE_TYPE(conf_type)) == 0) {
      char pongMsg[96];
      const char* myMode = (Udp_mode == UDP_MODE_BROADCAST) ? "master" : ((Udp_mode == UDP_MODE_LISTEN) ? "slave" : "standalone");
      snprintf(pongMsg, sizeof(pongMsg), "PONG|%s|%s|%s", MODULE_TYPE(conf_type), MODULE_sub_TYPE(conf_sub_type), myMode);
      udp_reply(from, from_port, pongMsg, strlen(pongMsg));
    }
    return;
  }

  if (strncmp(packet, "PONG|", 5) == 0) {
    addDeviceToList(from.toString().c_str(), packet + 5); 
    return; 
  }

  if (Udp_mode == UDP_MODE_LISTEN) {
    const char* pipeChar = strchr(packet, '|');
    if (pipeChar != nullptr) {
      char receivedSubType[32];
      size_t subTypeLen = pipeChar - packet;
      if (subTypeLen > 31) subTypeLen = 31;
      strncpy(receivedSubType, packet, subTypeLen);
      receivedSubType[subTypeLen] = '\0';

      const char* actualPayload = pipeChar + 1;

      if (strcmp(receivedSubType, MODULE_sub_TYPE(conf_sub_type)) == 0) {
        bool backupMaster = WS2812FXStripSettings.udpMaster;
        WS2812FXStripSettings.udpMaster = false; 

        CheckPayload(actualPayload, strlen(actualPayload));

        WS2812FXStripSettings.udpMaster = backupMaster;
      }
    }
  }
}


static void udp_save_settings() {
  serialize_esp_settings_to_path(esp_settings_path);
}

void udp_load_settings() {
  File f = LittleFS.open(esp_settings_path, "r");
  if (!f) return;

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) return;

  JsonObjectConst u = doc[F("udp")];
  if (u.isNull()) return;

  const uint8_t m = u[F("mode")] | (uint8_t)UDP_MODE_LISTEN;
  Udp_mode = (m <= UDP_MODE_BROADCAST) ? m : (uint8_t)UDP_MODE_OFF;
  
  WS2812FXStripSettings.udpMaster   = (Udp_mode == UDP_MODE_BROADCAST);
  WS2812FXStripSettings.udpReciever = (Udp_mode == UDP_MODE_LISTEN);

  const uint16_t p = u[F("port")] | UDP_DEFAULT_PORT;
  udpPort = (p > 0) ? p : UDP_DEFAULT_PORT;
}

void udp_cs_init() {
  udp_last_ip = WiFi.localIP();
  udp_bind();
}

void addDeviceToList(const char* ip, const char* typeData) {
  for (int i = 0; i < discoveredDeviceCount; i++) {
    if (strcmp(discoveredDevices[i].ip, ip) == 0) {
      discoveredDevices[i].lastSeen = millis();  
      strncpy(discoveredDevices[i].type, typeData, 63);
      discoveredDevices[i].type[63] = '\0';
      return;
    }
  }
  if (discoveredDeviceCount >= MAX_DISCOVERED_DEVICES) return;

  strncpy(discoveredDevices[discoveredDeviceCount].ip, ip, 15);
  discoveredDevices[discoveredDeviceCount].ip[15] = '\0';
  strncpy(discoveredDevices[discoveredDeviceCount].type, typeData, 63);
  discoveredDevices[discoveredDeviceCount].type[63] = '\0';
  discoveredDevices[discoveredDeviceCount].lastSeen = millis();
  discoveredDeviceCount++;
}

void sendUdpUnicastToGroup(const char* payload, size_t len) {
  if (Udp_mode != UDP_MODE_BROADCAST) return;

  char syncPayload[128];
  snprintf(syncPayload, sizeof(syncPayload), "%s|%s", MODULE_sub_TYPE(conf_sub_type), payload);

  const char* localSubType = MODULE_sub_TYPE(conf_sub_type);
  const char* localType = MODULE_TYPE(conf_type);

  char targetMatchString[64];
  snprintf(targetMatchString, sizeof(targetMatchString), "%s|%s", localType, localSubType);
  size_t matchLen = strlen(targetMatchString);

  for (int i = 0; i < discoveredDeviceCount; i++) {
    yield();
    if (strncmp(discoveredDevices[i].type, targetMatchString, matchLen) == 0 && 
       (discoveredDevices[i].type[matchLen] == '\0' || discoveredDevices[i].type[matchLen] == '|')) {
      
      IPAddress targetIP;
      if (targetIP.fromString(discoveredDevices[i].ip)) {
        udp_reply(targetIP, UDP_LOCAL_PORT, syncPayload, strlen(syncPayload));
      }
    }
  }
  lastUdpSendTime = millis();
}



void handleUdpSync_loop() {
  if (WiFi.status() != WL_CONNECTED) {
    udp_connected = 0;
    return;
  }

  if (WiFi.localIP() != udp_last_ip) {
    udp_last_ip = WiFi.localIP();
    udp_bind();
    return;
  }

  if (Udp_mode == UDP_MODE_OFF) return;

  const int size = udp.parsePacket();
  if (size > 0) {
    const IPAddress from = udp.remoteIP();
    const uint16_t  port = udp.remotePort();
    const int got = udp.read((uint8_t*)udp_rx, sizeof(udp_rx) - 1);
    if (got > 0) {
      udp_rx[got] = '\0';
      udp_connected = 1;
      udp_handle_packet(udp_rx, (size_t)got, from, port);
    }
  }

  if (Udp_mode == UDP_MODE_BROADCAST) {
    const uint32_t now = millis();
    if (now - udp_last_beacon >= UDP_BEACON_MS) {
      udp_last_beacon = now;
      char out[160];
      const size_t n = udp_build_identity(out, sizeof(out));
      udp_reply(IPAddress(255, 255, 255, 255), udpPort, out, n);
    }
  }
}

void udp_send_json(Print& out) {
  JsonDocument doc;
  doc[F("conn")]      = udp_connected;
  doc[F("port")]      = udpPort;
  doc[F("mode")]      = udp_mode_str();
  doc[F("mode_n")]    = Udp_mode;
  doc[F("listen")]    = UDP_LOCAL_PORT;
  const IPAddress ip  = WiFi.localIP();
  char ipbuf[16];
  snprintf(ipbuf, sizeof(ipbuf), "%u.%u.%u.%u",
           (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);
  doc[F("ip")] = ipbuf;
  
  doc.shrinkToFit();
  serializeJson(doc, out);
}

static inline void udp_no_cache(AsyncWebServerResponse* response) {
  response->addHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
  response->addHeader(F("Pragma"), F("no-cache"));
  response->addHeader(F("Expires"), F("-1"));
}

void serverOn_UDP() {
  server.on(serverURL_UDP_list, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    udp_send_json(*response);
    request->send(response);
  });

  server.on(serverURL_get_UDP, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    udp_send_json(*response);
    request->send(response);
  });

  server.on(serverURL_set_UDP, HTTP_ANY, [](AsyncWebServerRequest* request) {
    bool changed = false;
    if (request->hasArg("mode")) {
      udp_set_mode((uint8_t)atoi(request->arg("mode").c_str()));
      changed = true;
    }
    if (request->hasArg("port")) {
      const int p = atoi(request->arg("port").c_str());
      if (p > 0 && p < 65536) { udpPort = (uint16_t)p; changed = true; }
    }
    if (request->hasArg("listen")) {
      udp_bind();
      changed = true;
    }
    if (changed) udp_save_settings();
    request->send(changed ? 200 : 400, F("text/plain"), changed ? F("OK") : F("ERR"));
  });

  server.on(serverURL_UDP_discover, HTTP_GET, [](AsyncWebServerRequest* request) {
    discoveredDeviceCount = 0;
    discoverSameModules();
    request->send(200, F("text/plain"), F("Searching started..."));
  });

  server.on(serverURL_UDP_list, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    udp_send_json(*response);
    request->send(response);
  });

  server.on(serverURL_get_UDP, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    udp_send_json(*response);
    request->send(response);
  });

  server.on(serverURL_set_UDP, HTTP_ANY, [](AsyncWebServerRequest* request) {
    bool changed = false;
    if (request->hasArg("mode")) {
      udp_set_mode((uint8_t)atoi(request->arg("mode").c_str()));
      changed = true;
    }
    if (request->hasArg("port")) {
      const int p = atoi(request->arg("port").c_str());
      if (p > 0 && p < 65536) { udpPort = (uint16_t)p; changed = true; }
    }
    if (request->hasArg("listen")) {
      udp_bind();
      changed = true;
    }
    if (changed) udp_save_settings();
    request->send(changed ? 200 : 400, F("text/plain"), changed ? F("OK") : F("ERR"));
  });

  server.on("/udp/list", HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();

    for (int i = 0; i < discoveredDeviceCount; i++) {
      JsonObject obj = arr.add<JsonObject>();
      obj[F("ip")] = discoveredDevices[i].ip;
      
      const char* lastPipe = strrchr(discoveredDevices[i].type, '|');
      bool formatValid = false;
      if (lastPipe != nullptr) {
        const char* modePtr = lastPipe + 1;
        if (strcmp(modePtr, "master") == 0 || strcmp(modePtr, "slave") == 0 || strcmp(modePtr, "standalone") == 0) {
          obj[F("mode")] = modePtr;
          size_t typeLen = lastPipe - discoveredDevices[i].type;
          char typeBuf[64];
          if (typeLen > 63) typeLen = 63;
          strncpy(typeBuf, discoveredDevices[i].type, typeLen);
          typeBuf[typeLen] = '\0';
          obj[F("type")] = typeBuf;
          formatValid = true;
        }
      }
      if (!formatValid) {
        obj[F("type")] = discoveredDevices[i].type;
        obj[F("mode")] = F("unknown");
      }
    }
    doc.shrinkToFit();
    serializeJson(doc, *response);
    request->send(response);
  });

  server.on(serverURL_get_HTML, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncWebServerResponse* response = request->beginResponse_P(200, F("text/html"), udp_html_gz, udp_html_gz_len);
    response->addHeader(F("Content-Encoding"), F("gzip"));
    udp_no_cache(response);
    request->send(response);
  });
}

#endif 