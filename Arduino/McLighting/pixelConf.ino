void TriggerStripSave_loop() {

  if (triggerSaveStripConfig) {
    triggerSaveStripConfig = false;
    save_strip_config_ticker.detach();
    write_strip_config_FS();
  }

  if (triggerSaveStripState) {
    triggerSaveStripState = false;
    save_strip_state_ticker.detach();
    write_strip_state_FS();
  }
}

void handle_strip_state(AsyncWebServerRequest * request) {
  bool updateStrip = false;

  #ifdef DEBUG
    const int params = request->params();
    for (int i = 0; i < params; i++) {
      const AsyncWebParameter* p = request->getParam(i);
      DEBUG_PRINTF("Param name: %s | value: %s\r\n", p->name().c_str(), p->value().c_str());
    }
  #endif

  if (request->hasParam("ct", true)) {
    uint16_t pixelCt = request->getParam("ct", true)->value().toInt();
    if (pixelCt > 0 && pixelCt != WS2812FXStripSettings.stripSize) {
      WS2812FXStripSettings.stripSize = pixelCt;
      updateStrip = true;
      publish_WS( notify_OK);
    }
  }

  if (request->hasParam("rgbo", true)) {
    // value().c_str() is compared in place: no String copy per request.
    const char* RGBOrder = request->getParam("rgbo", true)->value().c_str();
         if (strcasecmp(RGBOrder, "grb") == 0) { WS2812FXStripSettings.RGBOrder = NEO_GRB; updateStrip = true; }
    else if (strcasecmp(RGBOrder, "gbr") == 0) { WS2812FXStripSettings.RGBOrder = NEO_GBR; updateStrip = true; }
    else if (strcasecmp(RGBOrder, "rgb") == 0) { WS2812FXStripSettings.RGBOrder = NEO_RGB; updateStrip = true; }
    else if (strcasecmp(RGBOrder, "rbg") == 0) { WS2812FXStripSettings.RGBOrder = NEO_RBG; updateStrip = true; }
    else if (strcasecmp(RGBOrder, "brg") == 0) { WS2812FXStripSettings.RGBOrder = NEO_BRG; updateStrip = true; }
    else if (strcasecmp(RGBOrder, "bgr") == 0) { WS2812FXStripSettings.RGBOrder = NEO_BGR; updateStrip = true; }
  }

  if (request->hasParam("pin", true)) {
    const uint8_t pin = (uint8_t)request->getParam("pin", true)->value().toInt();

    #if defined(ESP8266)
      // Pins that can drive a strip on the ESP8266 (GPIO6-11 are the flash).
      if (pin == 16 || pin == 5 || pin == 4 || pin == 0 || pin == 2 || pin == 14 || pin == 12 || pin == 13 || pin == 15 || pin == 3 || pin == 1) {
    #else
      // ESP32: any output-capable pin except 6-11 (flash) and 34-39 (input only).
      if (pin <= 33 && pin >= 0 && pin != 6 && pin != 7 && pin != 8 && pin != 9 && pin != 10 && pin != 11) {
    #endif
      if (WS2812FXStripSettings.pin != pin) {
        WS2812FXStripSettings.pin = pin;
        updateStrip = true;
      }
    }
  }

  if (request->hasParam("pixtype", true)) {
    uint8_t pix = request->getParam("pixtype", true)->value().toInt();
    if (WS2812FXStripSettings.pixelType != pix) {
      WS2812FXStripSettings.pixelType = pix;
      updateStrip = true;
    }
  }

  if (updateStrip) {
    if (strip) ws2812fx_mode = strip->getMode();
    init_Strip();

    if (strip) {
      strip->setMode(ws2812fx_mode);
      strip->trigger();
    }

    save_strip_config_ticker.detach();
    save_strip_config_ticker.once(save_ticker_config_time, Trigger_Save_Config);

    DEBUG_PRINTLN(F("Strip cfg saved"));
  }

  request->send(200, F("application/json"), F("{\"status\":\"success\"}"));
}
