// -- feature switches (0 = off) --
#define ENABLE_DEBUG_service       0
#define ENABLE_webSockets_service  1
#define ENABLE_MQTT_service        1
#define ENABLE_OTA_service         0
#define ENABLE_MDNS_service        1
#define ENABLE_UDP_service         1
#define ENABLE_FS_Editor_service   1
#define FIRMWARE_UPDATE_service    0
#define PASSWD_PROTECTED_service   0
#define ENABLE_BLINK_service       0 // leave "O" if u using PIN2
// 1 = index page from PROGMEM, 0 = index.html(.gz) from LittleFS
#define include_indexHTML          1


#include "define.h"
#include "ESP_settings.h"
#include "library.h"
#include "enum_stuff.h"
#include "helpers.h"
#include "library_state.h"

#if include_indexHTML == 1
  #include "index_HTML.h"
#endif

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

// (WS2812FX) ------
#include "palette_custom.h"
#include "palette_built_in.h"
#include "pixel_settings.h"
#include "strip_state.h"
#include "strip_config.h"
#ifdef ENABLE_LEGACY_ANIMATIONS
  #include "colormodes.h"
#endif

static void init_webserver_routes() {
  init_firmwareUpdater();
  WIFIMANAGER_server_path();
  init_WEB_server();

  #ifdef ENABLE_UDP
    serverOn_UDP();
  #endif
}

void setup() {
  #ifdef ENABLE_DEBUG
    Serial.begin(115200);
    delay(50);
    DEBUG_PRINTLN();
    DEBUG_PRINTF_P("McLighting %s (%s)\n", FIRMWARE_VERSION, FW_BOARD_TYPE_STR);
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
  init_global_login();

  initWMConfigDefaults();
  init_CUSTOM_WIFI();

  init_webserver_routes();


  init_palette_custom_json();
  init_strip_config_path();
  init_strip_state_path();
  init_Strip();

  #ifdef ENABLE_UDP
    udp_cs_init();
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

  server.begin();
  DEBUG_PRINTF_P("-BORAD-READY, heap: %u B, frag: %u %%\n", (unsigned)ESP.getFreeHeap(), (unsigned)heapFragmentation());
}

void loop() {
  loop_CUSTOM_WIFI();

  #ifdef ENABLE_webSockets
    static uint32_t ws_cleanup_at = 0;
    if (millis() - ws_cleanup_at >= 1000) {
      ws_cleanup_at = millis();
      ws.cleanupClients(WS_MAX_CLIENTS);
    }
  #endif

  #ifdef ENABLE_MQTT
    MQTT_LOOP();
  #endif

  const uint32_t currentMillis = millis();

  if (currentMillis - loop_time_1h >= interval_1h) {
    loop_time_1h = currentMillis;
    #ifdef PASSWD_PROTECTED
      tokenTimeOut();
    #endif
  }

  if (currentMillis - loop_time_30s >= interval_30s) {
    loop_time_30s = currentMillis;
    ws_publish_info();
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


  #ifdef ENABLE_BLINK
    wifiConnectingLedStatus();
    run_ESP_Blink();
  #endif

  client_state();
  esp_reboot_timer();
  TriggerStripSave_loop();

  strip_service_loop();

  services_poll();
  //loop_MDNS(); // OLD

  delay(1);
}
