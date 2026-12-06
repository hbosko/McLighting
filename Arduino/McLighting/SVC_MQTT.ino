
#ifdef ENABLE_MQTT

uint32_t lastReconnectMQTT = 0;
bool     reconnectMqtt     = false;

constexpr uint32_t MQTT_RETRY_MIN_MS = 10000;
constexpr uint32_t MQTT_RETRY_MAX_MS = 300000;
uint32_t mqtt_retry_ms = MQTT_RETRY_MIN_MS;

volatile bool mqtt_info_pending = false;

uint32_t mqtt_tick_5s     = 0;
uint32_t mqtt_tick_30s    = 0;
uint32_t mqtt_state_hash  = 0;     // FNV-1a of the last state sent, 0 = none yet

const char sTopicFormat[] PROGMEM = "%s/%s/%s";   // prefix / name / topic

bool mqtt_buildTopic(char* out, size_t out_len, const char* topic) {
  if (out == nullptr || out_len == 0) return false;
  const int n = snprintf_P(out, out_len, sTopicFormat, MODULE_TYPE(conf_type), device_name, topic ? topic : "");
  return n > 0 && (size_t)n < out_len;
}

// True when `topic` ends with "/<suffix>".
static bool topic_ends_with(const char* topic, const char* suffix) {
  if (topic == nullptr || suffix == nullptr) return false;
  const size_t tlen = strlen(topic);
  const size_t slen = strlen(suffix);
  if (slen == 0 || tlen < slen) return false;
  if (strcmp(topic + (tlen - slen), suffix) != 0) return false;
  return (tlen == slen) || (topic[tlen - slen - 1] == '/');
}

void publish_Mqtt(const char* topic, const char* msg, size_t len) {
  if (MQTT_connected != 1 || msg == nullptr) return;

  char pubuf[128];
  if (!mqtt_buildTopic(pubuf, sizeof(pubuf), topic)) {
    DEBUG_PRINTLN(F("MQTT topic too long, dropped"));
    return;
  }
  const size_t payloadLen = (len > 0) ? len : strlen(msg);
  mqttClient.publish(pubuf, 0, false, msg, payloadLen);
  //DEBUG_PRINTF_P("pub %s | msg: %s\n", pubuf, msg);

  DEBUG_PRINTF_P(" -pub %s\n", pubuf);
  DEBUG_PRINTF_P(" --msg: %s\n", msg); 
}

void subscribeMqtt(const char* topic) {
  if (MQTT_connected != 1) return;

  char subuf[128];
  if (!mqtt_buildTopic(subuf, sizeof(subuf), topic)) return;
  mqttClient.subscribe(subuf, 1);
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
  mqttClient.setCleanSession(true);
  mqttClient.setKeepAlive(15);
  mqttClient.setCredentials(WMconfig.WMmqttUser, WMconfig.WMmqttPass);
  mqttClient.setServer(WMconfig.WMmqttServer, WMconfig.WMmqttPort);
}

void connectToMqtt() {
  if (MQTT_connected == 1) return;
  if (WMconfig.WMmqttServer[0] == '\0') return; 
  DEBUG_PRINTLN(F("MQTT connecting..."));
  mqttClient.connect();
}


// Built and published from loop(), never from inside the MQTT callback: a 1 KB
// JSON document there runs while the client still holds its own buffers.
void mqtt_publish_ESP_info(const char* topic) {
  if (MQTT_connected != 1) return;
  const size_t n = ESPinfo_json(json_scratch, sizeof(json_scratch));
  if (n == 0) {
    DEBUG_PRINTLN(F("MQTT: info document does not fit the buffer, not published"));
    return;
  }
  publish_Mqtt(topic, json_scratch, n);
}

static uint32_t fnv1a(const char* p, size_t n) {
  uint32_t h = 2166136261UL;
  while (n--) { h ^= (uint8_t)*p++; h *= 16777619UL; }
  return h ? h : 1;                  // 0 is reserved for "nothing sent yet"
}

// Streams the strip state into json_scratch and publishes it on "<prefix>/state".
// force = false: skipped when the bytes are the same as the last send.
void mqtt_publish_STRIP_state(bool force) {
  if (MQTT_connected != 1) return;
  BufPrint sink(json_scratch, sizeof(json_scratch));
  strip_status_json(sink);
  if (sink.overflow || sink.len == 0) return;
  json_scratch[sink.len] = '\0';

  const uint32_t h = fnv1a(json_scratch, sink.len);
  if (!force && h == mqtt_state_hash) return;
  mqtt_state_hash = h;
  publish_Mqtt(mqtt_state, json_scratch, sink.len);
}

static void mqtt_periodic(uint32_t now) {
  if (mqtt_info_pending) {
    mqtt_info_pending = false;
    mqtt_publish_ESP_info(mqtt_announce);
    mqtt_publish_STRIP_state(true);
    return;
  }
  if (now - mqtt_tick_30s >= interval_30s) {
    mqtt_tick_30s = now;
    mqtt_publish_ESP_info(mqtt_ESPinfo);
    return;
  }
  if (now - mqtt_tick_5s >= interval_5s) {
    mqtt_tick_5s = now;
    mqtt_publish_STRIP_state(false);
  }
}

void MQTT_LOOP() {
  if (MQTT_connected == 1) {
    mqtt_periodic(millis());
    return;
  }
  if (WiFi.status() != WL_CONNECTED) return;

  const uint32_t now = millis();
  if (now - lastReconnectMQTT >= mqtt_retry_ms) {
    lastReconnectMQTT = now;
    if (WMconfig.WMmqttServer[0] != '\0') {
      mqtt_retry_ms = (mqtt_retry_ms * 2 > MQTT_RETRY_MAX_MS) ? MQTT_RETRY_MAX_MS : mqtt_retry_ms * 2;
    }
    connectToMqtt();
  }
}

void onMqttConnect(bool sessionPresent) {
  MQTT_connected = 1;
  mqtt_retry_ms  = MQTT_RETRY_MIN_MS;
  (void)sessionPresent;

  DEBUG_PRINTLN(F("MQTT connected."));

  subscribeMqtt(mqtt_ping);
  subscribeMqtt(mqtt_reboot);
  #ifdef FIRMWARE_UPDATE
    subscribeMqtt(mqtt_firmware);
  #endif

    mqtt_publish_ESP_info(mqtt_announce);

  mqtt_tick_5s  = millis();
  mqtt_tick_30s = mqtt_tick_5s;
  mqtt_state_hash   = 0;
  mqtt_info_pending = true;
}

void onMqttDisconnect(AsyncMqttClientDisconnectReason reason) {
  DEBUG_PRINTF_P("MQTT disconnected, reason %d\n", (int)reason);
  MQTT_connected    = 0;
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

void onMqttMessage(const char* topic, char* payload, AsyncMqttClientMessageProperties properties,
                   size_t len, size_t index, size_t total) {
  (void)properties;
  if (index != 0 || len != total) return; 
  if (payload == nullptr) return;

  DEBUG_PRINTF_P("MQTT %s: %.*s\n", topic, (int)len, payload);

  #ifdef FIRMWARE_UPDATE
    if (topic_ends_with(topic, mqtt_firmware)) {
      CheckPayload_fw(payload, len);
      return;
    }
  #endif

  if (topic_ends_with(topic, mqtt_ping)) {
    mqtt_info_pending = true; 
    return;
  }

  if (topic_ends_with(topic, mqtt_reboot)) {
    if (len == 3 && strncmp(payload, "rbt", 3) == 0) esp_reboot = true;
    return;
  }

  CheckPayload(payload, len);
}

#endif 
