#ifdef ENABLE_OTA

void init_OTA(const char* ota_name) {
  DEBUG_PRINTLN(F("OTA enabled"));
  OTA_enabled = 1;

  ArduinoOTA.setHostname(ota_name);
  ArduinoOTA.setPassword(login_password);

  ArduinoOTA.onStart([]() {
    const bool is_flash = (ArduinoOTA.getCommand() == U_FLASH);
    DEBUG_PRINTLN(is_flash ? F("OTA: sketch") : F("OTA: filesystem"));
    notifyClients(notify_evt, "OTA start");
  });

  ArduinoOTA.onEnd([]() {
    DEBUG_PRINTLN(F("OTA end"));
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    if (total == 0) return;
    const unsigned int percent = (progress * 100) / total;
    static unsigned int last = 101;
    if (percent / 10 == last / 10) return;     // one line per 10 %
    last = percent;
    DEBUG_PRINTF_P("OTA %u %%\n", percent);
  });

  ArduinoOTA.onError([](ota_error_t error) {
    DEBUG_PRINTF_P("OTA error %u: ", error);
    if (error == OTA_AUTH_ERROR)         DEBUG_PRINTLN(F("auth"));
    else if (error == OTA_BEGIN_ERROR)   DEBUG_PRINTLN(F("begin"));
    else if (error == OTA_CONNECT_ERROR) DEBUG_PRINTLN(F("connect"));
    else if (error == OTA_RECEIVE_ERROR) DEBUG_PRINTLN(F("receive"));
    else if (error == OTA_END_ERROR)     DEBUG_PRINTLN(F("end"));
  });

  ArduinoOTA.begin();
}

#endif

// -------- mDNS
#ifdef ENABLE_MDNS

void init_MDNS(const char* md_name) {
  MDNS_enabled = 1;
  if (!MDNS.begin(md_name)) {
    DEBUG_PRINTLN(F("mDNS begin failed"));
    MDNS_connected = 0;
    return;
  }
  MDNS_connected = 1;
  DEBUG_PRINTF_P("mDNS: %s.local\n", md_name);

  MDNS.addService(MDNS_SERVICE_NAME, MDNS_PROTOCOL, MDNS_PORT);

  char mac[18];
  copy_cstr(mac, sizeof(mac), WiFi.macAddress().c_str());

  char rom[16];
  #if defined(ESP8266)
    formatBytesToString(ESP.getFlashChipRealSize(), rom, sizeof(rom));
  #else
    formatBytesToString(ESP.getFlashChipSize(), rom, sizeof(rom));
  #endif

  MDNS.addServiceTxt(MDNS_SERVICE_NAME, MDNS_PROTOCOL, "brd",  ARDUINO_BOARD);
  MDNS.addServiceTxt(MDNS_SERVICE_NAME, MDNS_PROTOCOL, "ver",  FIRMWARE_VERSION);
  MDNS.addServiceTxt(MDNS_SERVICE_NAME, MDNS_PROTOCOL, "mac",  mac);
  MDNS.addServiceTxt(MDNS_SERVICE_NAME, MDNS_PROTOCOL, "name", device_name);
  MDNS.addServiceTxt(MDNS_SERVICE_NAME, MDNS_PROTOCOL, "rom",  rom);
}

void loop_MDNS() {
  #if defined(ESP8266)
    if (MDNS_connected) MDNS.update();
  #endif
}

#else
void loop_MDNS() {}
#endif
