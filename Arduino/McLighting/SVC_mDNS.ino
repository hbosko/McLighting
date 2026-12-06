#ifdef ENABLE_MDNS_OLD

  void init_MDNS(const char* md_name) {
    MDNS_enabled = 1;
    if (!MDNS.begin(md_name)) {
      DEBUG_PRINTLN(F("mDNS begin failed"));
      MDNS_connected = 0;
      return;
    } else {
        DEBUG_PRINTF_P("mDNS responder started: %s\r\n", md_name);
        MDNS_connected = 1;
    }
    DEBUG_PRINTLN();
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
    MDNS.update();
  }

#endif
