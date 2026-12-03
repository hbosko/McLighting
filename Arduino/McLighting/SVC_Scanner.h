#pragma once

// Do not request more often than 5 seconds (WiFi.scanNetworks(true) is async).
void scanWifi(Print& output) {
  JsonDocument doc;
  JsonArray networks = doc.to<JsonArray>();

  const int n = WiFi.scanComplete();

  if (n == WIFI_SCAN_RUNNING || n == WIFI_SCAN_FAILED) {
    WiFi.scanNetworks(true);
    networks.add(F("scanning"));
  }
  else if (n == 0) {
    networks.add(F("wifiNotFound"));
    WiFi.scanDelete();
    WiFi.scanNetworks(true);
  }
  else {

    const int max_n = (n > (int)WIFI_SCAN_MAX) ? (int)WIFI_SCAN_MAX : n;
    uint8_t indices[WIFI_SCAN_MAX];
    for (int i = 0; i < max_n; i++) indices[i] = (uint8_t)i;

    for (int i = 0; i < max_n; i++) {
      for (int j = i + 1; j < max_n; j++) {
        if (WiFi.RSSI(indices[j]) > WiFi.RSSI(indices[i])) {
          uint8_t t = indices[i]; indices[i] = indices[j]; indices[j] = t;
        }
      }
    }

    for (int i = 0; i < max_n; i++) {
      const uint8_t idx = indices[i];
      char ssid[33];
      copy_cstr(ssid, sizeof(ssid), WiFi.SSID(idx).c_str());
      if (ssid[0] == '\0') continue;

      JsonObject netObj = networks.add<JsonObject>();
      netObj[F("rssi")]   = WiFi.RSSI(idx);
      netObj[F("ql")]     = getRSSIasQuality((int8_t)WiFi.RSSI(idx));
      netObj[F("ssid")]   = ssid;
      netObj[F("bssid")]  = WiFi.BSSIDstr(idx);
      netObj[F("ch")]     = WiFi.channel(idx);
      netObj[F("secure")] = WiFi.encryptionType(idx);
      #if defined(ESP8266)
        netObj[F("hidden")] = WiFi.isHidden(idx);
      #else
        netObj[F("hidden")] = false;
      #endif
    }

    WiFi.scanDelete();
    WiFi.scanNetworks(true);
  }

  serializeJson(doc, output);
}

void scan_i2c(Print& output) {
  if (!MODULE_I2C) {
    output.print(F("{\"err\":\"I2C off\"}"));
    return;
  }

  JsonDocument doc;
  JsonArray addresses = doc.to<JsonArray>();
  bool foundAny = false;

  for (uint8_t address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    const uint8_t error = Wire.endTransmission();

    if (error == 0 || error == 4) {
      char hexStr[16];
      snprintf(hexStr, sizeof(hexStr), error == 0 ? "0x%02X" : "0x%02X_error", address);
      addresses.add(hexStr);
      foundAny = true;
    }

    delay(1);
  }

  if (!foundAny) addresses.add(F("no addresses"));

  serializeJson(doc, output);
}
