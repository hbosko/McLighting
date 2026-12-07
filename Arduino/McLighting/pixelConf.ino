
void handle_strip_state(AsyncWebServerRequest* request) {
  StripSettings_t next = StripSettings;
  bool bad = false;

  const AsyncWebParameter* p = request->getParam("ct", true);
  if (p != nullptr) {
    const long v = atol(p->value().c_str());
    if (v >= 1 && v <= (long)STRIP_MAX_LEDS) next.stripSize = (uint16_t)v; else bad = true;
  }

  p = request->getParam("rgbo", true);
  if (p != nullptr && !strip_parse_rgb_order(p->value().c_str(), next.RGBOrder)) bad = true;

  p = request->getParam("pin", true);
  if (p != nullptr) {
    const long v = atol(p->value().c_str());
    if (strip_valid_pin((int)v)) next.pin = (uint8_t)v; else bad = true;
  }

  p = request->getParam("pixtype", true);
  if (p != nullptr) {
    const long v = atol(p->value().c_str());
    if (v == 1 || v == 2) next.pixelType = (uint8_t)v; else bad = true;
  }

  if (bad) {
    request->send(400, F("application/json"), F("{\"status\":\"error\",\"message\":\"invalid value\"}"));
    return;
  }

  if (next.stripSize != StripSettings.stripSize || next.RGBOrder != StripSettings.RGBOrder ||
      next.pin != StripSettings.pin || next.pixelType != StripSettings.pixelType) {
    StripSettings = next;
    strip_req_rebuild = true;
    strip_save_config_later();
  }
  request->send(200, F("application/json"), F("{\"status\":\"success\"}"));
}
