#pragma once

#include <Arduino.h>
#include <array>
#include <StreamString.h>
#include <ArduinoJson.h>
#include <LittleFS.h>

#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <ESP8266httpUpdate.h>
  #define FW_BOARD_TYPE_STR "esp8266"
  #define ESP_REBOOT ESP.reset()
#elif defined(ESP32)
  #include <WiFi.h>
  #include <AsyncTCP.h>
  #include <HTTPClient.h>
  #include <HTTPUpdate.h>
  #define FW_BOARD_TYPE_STR "esp32"
  #define ESP_REBOOT ESP.restart()
  #ifndef FORMAT_LITTLEFS_IF_FAILED
    #define FORMAT_LITTLEFS_IF_FAILED true
  #endif
  #ifndef LED_BUILTIN
    #define LED_BUILTIN 8
  #endif
#endif

#ifdef ENABLE_OTA
  #include <WiFiUdp.h>
  #include <ArduinoOTA.h>
#endif

// use this https://github.com/Aircoookie/ESPAsyncWebServer
#include "ESPAsyncWebServer.h"

#include <DNSServer.h>
#include "src/ESPAsyncHTTPUpdateServer/ESPAsyncHTTPUpdateServer.h"

#ifdef ENABLE_FS_Editor
  #include "src/SPIFFSEditor_MOD/SPIFFSEditor_MOD.h"
#endif

#ifdef ENABLE_MDNS
  #if defined(ESP8266)
    #include <ESP8266mDNS.h>
  #else
    #include <ESPmDNS.h>
  #endif
#endif

#include "src/AsyncMqttClient/AsyncMqttClient.h"

#ifdef ENABLE_UDP
  #include <WiFiUdp.h>
#endif

#include <Wire.h>


// Strip
// https://github.com/kitesurfer1404/WS2812FX
  //  #include <WS2812FX.h>
#include "src\WS2812FX\WS2812FX.h"
WS2812FX* strip;

#include <Ticker.h>

Ticker ticker;
Ticker save_strip_config_ticker;
Ticker save_strip_state_ticker;

volatile bool triggerSaveStripConfig = false;
volatile bool triggerSaveStripState  = false;

#include <FastLED.h>  //https://github.com/FastLED/FastLED

Ticker autoTicker;
int autoCount = 0;


#include <Wire.h>
  #include <OneWire.h>
  #include <DallasTemperature.h>
    OneWire oneWire(Dallass_pin);  // on pin X (a 4.7K pullup is necessary or 2k2 on 3.3v)
    DallasTemperature sensors(&oneWire);
