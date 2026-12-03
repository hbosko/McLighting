#ifdef ENABLE_MQTT

uint32_t lastReconnectMQTT = 0;
bool     reconnectMqtt    = false;
constexpr uint32_t MQTT_RETRY_MS = 10000;

const char sTopicFormat[] PROGMEM = "%s/%s/%s";   // prefix / name / topic

bool mqtt_buildTopic(char* out, size_t out_len, const char* topic) {
  if (out == nullptr || out_len == 0) return false;
  const int n = snprintf_P(out, out_len, sTopicFormat, MODULE_TYPE(conf_type), device_name, topic ? topic : "");
  return n > 0 && (size_t)n < out_len;
}

void publishMqtt(const char* topic, const char* msg, size_t len) {
  if (MQTT_connected != 1 || msg == nullptr) return;

  char pubuf[128];
  if (!mqtt_buildTopic(pubuf, sizeof(pubuf), topic)) {
    DEBUG_PRINTLN(F("MQTT topic too long, dropped"));
    return;
  }
  const size_t payloadLen = (len > 0) ? len : strlen(msg);
  mqttClient.publish(pubuf, 0, false, msg, payloadLen);
  DEBUG_PRINTF_P("pub %s -> %s\n", pubuf, msg);
}

void subscribeMqtt(const char* topic) {
  if (MQTT_connected != 1) return;

  char subuf[128];
  if (!mqtt_buildTopic(subuf, sizeof(subuf), topic)) return;
  mqttClient.subscribe(subuf, 2);
  DEBUG_PRINTF_P("sub %s\n", subuf);
}


void init_MQTT_async() {

  mqttClient.onConnect(onMqttConnect);
  mqttClient.onDisconnect(onMqttDisconnect);
  mqttClient.onMessage(onMqttMessage);
  mqttClient.onPublish(onMqttPublish);
  mqttClient.onSubscribe(onMqttSubscribe);
  mqttClient.onUnsubscribe(onMqttUnsubscribe);
  mqttClient.setClientId(device_name);
  mqttClient.setCredentials(WMconfig.WMmqttUser, WMconfig.WMmqttPass);
  mqttClient.setServer(WMconfig.WMmqttServer, WMconfig.WMmqttPort);
}

void connectToMqtt() {
  if (MQTT_connected == 1) return;
  DEBUG_PRINTLN(F("MQTT connecting..."));
  mqttClient.connect();
}

void MQTT_LOOP() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (MQTT_connected == 1) return;

  const uint32_t now = millis();
  if (now - lastReconnectMQTT >= MQTT_RETRY_MS) {
    lastReconnectMQTT = now;
    connectToMqtt();
  }
}

void onMqttConnect(bool sessionPresent) {
  MQTT_connected = 1;
  (void)sessionPresent;

  DEBUG_PRINTLN(F("MQTT connected."));

  subscribeMqtt(mqtt_ping);

  #ifdef FIRMWARE_UPDATE
    subscribeMqtt(mqtt_firmware);
  #endif
  subscribeMqtt(mqtt_reboot);

  char buf[MQTT_INFO_BUF_SIZE];
  ESPinfo_json(buf, sizeof(buf));
  notifyClients(mqtt_announce, buf);
}

void onMqttDisconnect(AsyncMqttClientDisconnectReason reason) {
  DEBUG_PRINTF_P("MQTT disconnected, reason %d\n", (int)reason);
  MQTT_connected   = 0;
  lastReconnectMQTT = millis();
}

void onMqttPublish(uint16_t packetId) {
  (void)packetId;
}

void onMqttSubscribe(uint16_t packetId, uint8_t qos) {
  DEBUG_PRINTF_P("sub ack %u qos %u\n", packetId, qos);
}

void onMqttUnsubscribe(uint16_t packetId) {
  (void)packetId;
}

void onMqttMessage(const char* topic, char* payload, AsyncMqttClientMessageProperties properties, size_t len, size_t index, size_t total) {
  (void)properties;
  if (index != 0 || len != total) return;

  DEBUG_PRINTF_P("MQTT %s: %.*s\n", topic, (int)len, payload);

  #ifdef FIRMWARE_UPDATE
    if (strstr(topic, mqtt_firmware) != nullptr) {
      CheckPayload_fw(payload, len);
      return;
    }
  #endif

  if (len == 4 && strncmp(payload, "ping", 4) == 0) {
    char buf[2048];
    ESPinfo_json(buf, sizeof(buf));
    notifyClients(mqtt_announce, buf);
    return;
  }

  if (strstr(topic, mqtt_reboot) != nullptr && len == 3 && strncmp(payload, "rbt", 3) == 0) {
    esp_reboot = true;
  }
}

#endif 