
void notifyClients(const char* topic, const char* msg) {
  if (msg == nullptr) return;

  if (!apActive) {
    #ifdef ENABLE_webSockets
      if (ws.count() > 0) ws.textAll(msg);
    #endif
  }

  #ifdef ENABLE_MQTT
    if (MQTT_connected == 1 && topic != nullptr && strcmp(topic, notify_none) != 0) {
      publishMqtt(topic, msg);
    }
  #endif

  #ifdef ENABLE_BLINK
    esp_blink_mode(ESP_led, blink_MSG);
  #endif
}
