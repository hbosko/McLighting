
// -- feature switches (0 = off) --
#define ENABLE_DEBUG_service 0
#define ENABLE_webSockets_service 1
#define ENABLE_MQTT_service 1
#define ENABLE_OTA_service 0
#define ENABLE_MDNS_service 1
#define ENABLE_UDP_service 1
#define ENABLE_FS_Editor_service 1
#define FIRMWARE_UPDATE_service 0
#define PASSWD_PROTECTED_service 0
#define ENABLE_BLINK_service 0
#define include_indexHTML 1
// 1 = index page from PROGMEM, 0 = index.html(.gz) from LittleFS


#include "define.h"
#include "ESP_settings.h"
#include "library.h"
#include "enum_stuff.h"
#include "helpers.h"
#include "library_state.h"
#include "prototype.h"
#include "SVC_MQTT.h"
#include "SVC_FS_editor.h"
#include "SVC_OTA.h"
#include "SVC_Scanner.h"
#include "MOD_esp_pin.h"
#include "WManagerCustom.h"

#ifdef ENABLE_UDP
#include "UDP_cs.h"
#endif

#include "palette_custom.h"    //ws2812
#include "palette_built_in.h"  //ws2812
#include "pixel_settings.h"
#include "strip_state.h"
#include "strip_config.h"
//#include "pixel_config.h"
#ifdef ENABLE_LEGACY_ANIMATIONS
#include "colormodes.h"
#endif

void setup() {
#ifdef ENABLE_DEBUG
  Serial.begin(115200);
  delay(50);
  DEBUG_PRINTLN();
  DEBUG_PRINTF_P("Wmanager %s (%s)\n", FIRMWARE_VERSION, FW_BOARD_TYPE_STR);
#endif

  init_ChipID();
  initCleanBoardName();

#if defined(ESP8266)
  if (!LittleFS.begin()) {
    DEBUG_PRINTLN(F("LittleFS mount failed"));
  } else {
    DEBUG_PRINTLN(F("LittleFS mounted"));
  }
#else
  if (!LittleFS.begin(FORMAT_LITTLEFS_IF_FAILED)) {
    DEBUG_PRINTLN(F("LittleFS mount failed"));
    return;
  }
  DEBUG_PRINTLN(F("LittleFS mounted"));
#endif

  init_esp_settings();

  init_global_login_guard();

  initWMConfigDefaults();

  init_CUSTOM_WIFI();

  init_firmwareUpdater();
  WIFIMANAGER_server_path();
  init_WEB_server();

#ifdef ENABLE_UDP
  udp_load_settings();
  serverOn_UDP();
  udp_cs_init();
#endif

#ifdef ENABLE_BLINK
  init_ESP_PIN();
#endif

#ifdef ENABLE_BLINK
  init_ESP_PIN();
#endif

#ifdef ENABLE_FS_Editor
  init_FS_editor();
#endif

#ifdef ENABLE_webSockets
  init_webSockets();
#endif

#ifdef ENABLE_MQTT
  init_MQTT_async();
#endif

#ifdef FIRMWARE_UPDATE
  httpUpdate_init();
#endif

  delay(50);
  init_palette_custom_json();
  delay(50);
  init_strip_state_path();
  delay(50);
  init_strip_config_path();
  delay(50);
  init_Strip();
  delay(50);

  DEBUG_PRINTF_P("-BORAD-READY, heap: %u B\n", (unsigned)ESP.getFreeHeap());
}

void loop() {
  loop_CUSTOM_WIFI();

#ifdef ENABLE_webSockets
  ws.cleanupClients(ws_max_clients);
#endif

#ifdef ENABLE_MQTT
  MQTT_LOOP();
#endif

  unsigned long currentMillis = millis();

  if (currentMillis - loop_time_1h >= interval_1h) {
    loop_time_1h = currentMillis;
#ifdef PASSWD_PROTECTED
    tokenTimeOut();
#endif
  }

  if (currentMillis - loop_time_5m >= interval_5m) {
    loop_time_5m = currentMillis;
  }

  if (currentMillis - loop_time_30s >= interval_30s) {
    loop_time_30s = currentMillis;
#ifdef ENABLE_MQTT
    if (MQTT_connected) {

      char buf[MQTT_INFO_BUF_SIZE];
      ESPinfo_json(buf, sizeof(buf));
      notifyClients(mqtt_ESPinfo, buf);
    }
#endif
  }

  if (currentMillis - loop_time_5s >= interval_5s) {
    loop_time_5s = currentMillis;
  }

#ifdef FIRMWARE_UPDATE
  httpUpdate_loop();
#endif

#ifdef ENABLE_UDP
  handleUdpSync_loop();
#endif

  loop_MDNS();

#ifdef ENABLE_BLINK
  wifiConnectingLedStatus();
  run_ESP_Blink();
#endif

  client_state();
  esp_reboot_timer();

  strip_service_loop();

  delay(1);
}
