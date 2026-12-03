
uint8_t heapFragmentation() {
#if defined(ESP8266)
  return static_cast<uint8_t>(ESP.getHeapFragmentation());
#elif defined(ESP32)
  const uint32_t freeHeap = ESP.getFreeHeap();
  if (freeHeap == 0) return 100;
  const uint32_t largestBlock = ESP.getMaxAllocHeap();
  return static_cast<uint8_t>(100U - ((largestBlock * 100U) / freeHeap));
#else
  return 0;
#endif
}

void ESPinfo(Print& output) {
  JsonDocument doc;

  JsonObject info = doc[F("info")].to<JsonObject>();
  info[F("ssid")]      = WiFi.SSID();
  info[F("name")]      = device_name;
  info[F("chp_id")]    = chipID_str;
  info[F("ip")]        = WiFi.localIP().toString();
  info[F("mac")]       = WiFi.macAddress();
  info[F("brd")]       = clean_board_name;
  info[F("fw")]        = FIRMWARE_VERSION;
  info[F("modul")]     = MODULE_TYPE(conf_type);
  info[F("sub_modul")] = MODULE_sub_TYPE(conf_sub_type);
  info[F("rssi_ql")]   = getRSSIasQuality((int8_t)WiFi.RSSI());
  info[F("rssi")]      = WiFi.RSSI();
  info[F("mhz")]       = ESP.getCpuFreqMHz();

  char up_buf[16];
  char ram_buf[16];
  char flash_buf[16];
  getUptime(up_buf, sizeof(up_buf));
  formatBytesToString(ESP.getFreeHeap(), ram_buf, sizeof(ram_buf));
  #if defined(ESP8266)
    formatBytesToString(ESP.getFlashChipRealSize(), flash_buf, sizeof(flash_buf));
  #else
    formatBytesToString(ESP.getFlashChipSize(), flash_buf, sizeof(flash_buf));
  #endif
  info[F("up")]           = up_buf;
  info[F("ram_free")]     = formatBytesToFloat(ESP.getFreeHeap());
  info[F("ram_free_str")] = ram_buf;
  info[F("flash")]        = flash_buf;
  info[F("json")]         = F(ARDUINOJSON_VERSION);
  info[F("mrbt")]         = manual_reboot_req;
  info[F("heap_frag")]    = heapFragmentation();

  #if defined(ESP8266)
    info[F("SDK")] = system_get_sdk_version();
    info[F("rst")] = ESP.getResetReason();
  #elif defined(ESP32)
    info[F("chiprev")]        = ESP.getChipRevision();
    info[F("chipmodel")]      = ESP.getChipModel();
    info[F("chipcores")]      = ESP.getChipCores();
    info[F("heap_total")]     = ESP.getHeapSize();
    info[F("heap_used")]      = ESP.getHeapSize() - ESP.getFreeHeap();
    info[F("heap_max_block")] = ESP.getMaxAllocHeap();
    info[F("heap_min_free")]  = ESP.getMinFreeHeap();
    info[F("SDK")]            = ESP.getSdkVersion();
    info[F("rst")]            = getResetReason_esp32();
  #endif

  JsonObject clientinfo = doc[F("clients")].to<JsonObject>();
  clientinfo[F("HTTP")]      = HTTP_client;
  clientinfo[F("LOGIN")]     = LOGIN_client;
  clientinfo[F("LOGOUT")]    = LOGOUT_client;
  clientinfo[F("WS")]        = WS_client;
  clientinfo[F("BRD")]       = Settings_client;
  clientinfo[F("notfound")]  = NotFound_client;
  clientinfo[F("Wifi_edit")] = wifi_edit_client;
  clientinfo[F("loged_out")] = client_loged_out;

  JsonObject conn = doc[F("conn")].to<JsonObject>();
  conn[F("HTTP")]       = WIFI_connected;
  conn[F("MQTT")]       = MQTT_connected;
  conn[F("MDNS")]       = MDNS_connected;

  JsonObject udp = doc[F("udp")].to<JsonObject>();
  #ifdef ENABLE_UDP
    conn[F("UDP")]      = udp_connected;
    udp[F("conn")]      = udp_connected;
    udp[F("port")]      = udp_get_port();
    udp[F("mode")]      = udp_mode_str();
  #else
    conn[F("UDP")]      = 0;
    udp[F("conn")]      = 0;
    udp[F("port")]      = 0;
    udp[F("mode")]      = F("off");
  #endif

  JsonObject services = doc[F("services")].to<JsonObject>();
  services[F("HTTP")]   = HTTP_enabled;
  services[F("WS")]     = WS_enabled;
  services[F("MDNS")]   = MDNS_enabled;
  services[F("OTA")]    = OTA_enabled;
  /*
    JsonObject modulez = doc[F("modules")].to<JsonObject>();
    modulez[F("I2C")]     = MODULE_I2C;
    modulez[F("SPI")]     = MODULE_SPI;
    modulez[F("Display")] = MODULE_Display;
    modulez[F("OneWire")] = MODULE_OneWire;
  */

  serializeJson(doc, output);
}

size_t ESPinfo_json(char* out, size_t out_len) {
  if (out == nullptr || out_len == 0) return 0;
  JsonDocument doc;
  struct BufPrint : Print {
    char* buf; size_t cap; size_t len;
    BufPrint(char* b, size_t c) : buf(b), cap(c), len(0) {}
    size_t write(uint8_t ch) override {
      if (len + 1 >= cap) return 0;
      buf[len++] = (char)ch;
      return 1;
    }
    size_t write(const uint8_t* data, size_t n) override {
      const size_t room = cap - 1 - len;
      if (n > room) n = room;
      memcpy(buf + len, data, n);
      len += n;
      return n;
    }
  } sink(out, out_len);

  ESPinfo(sink);
  out[sink.len] = '\0';
  return sink.len;
}
