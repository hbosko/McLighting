#pragma once

#ifndef LED_PIN
  #define LED_PIN 2
#endif
#ifndef NUMLEDS
  #define NUMLEDS 100 
#endif

#ifndef LED_KHZ_TYPE
  #define LED_KHZ_TYPE 2
#endif

#if defined(ESP8266)
  constexpr uint16_t STRIP_MAX_LEDS = 1000;   // 3 KB of pixel buffer; 8266 has ~40 KB heap
#else
  constexpr uint16_t STRIP_MAX_LEDS = 2000;
#endif

#define CUSTOM_WS2812FX_ANIMATIONS

uint8_t ws2812fx_mode  = 40;
uint8_t ws2812fx_speed = 156;   // 0..255 UI scale, see convertSpeed()
uint8_t brightness     = 196;

struct LEDState { uint8_t red, green, blue; };
LEDState main_color = { 64, 254, 128 };

uint8_t paletteIdx            = 4;
bool    isCustomPaletteActive = false;  // a palette (built-in OR custom) drives the colours
bool    paletteIsCustom       = false;  // paletteIdx indexes the custom table, not the built-in one

volatile bool strip_req_mode      = false;   // ws2812fx_mode changed
volatile bool strip_req_color     = false;   // main_color / palette changed
volatile bool strip_req_speed     = false;
volatile bool strip_req_bright    = false;
volatile bool strip_req_on        = false;   // leave "off" / start the effect engine
volatile bool strip_req_off       = false;
volatile bool strip_req_rebuild   = false;   // strip size / pin / order / type changed
volatile bool strip_req_show      = false;   // pixels painted by hand, push them out

volatile bool strip_paint_mode    = false;

#if defined(ESP32)
  SemaphoreHandle_t strip_mutex = nullptr;
  #define STRIP_LOCK()   do { if (strip_mutex != nullptr) xSemaphoreTake(strip_mutex, portMAX_DELAY); } while (0)
  #define STRIP_UNLOCK() do { if (strip_mutex != nullptr) xSemaphoreGive(strip_mutex); } while (0)
#else
  #define STRIP_LOCK()   do {} while (0)
  #define STRIP_UNLOCK() do {} while (0)
#endif

constexpr uint32_t STRIP_SAVE_DELAY_MS = 5000;
volatile uint32_t  strip_state_save_at  = 0;
volatile uint32_t  strip_config_save_at = 0;

struct StripSettings_t {
  uint16_t stripSize = NUMLEDS;
  uint8_t  RGBOrder  = NEO_GRB;
  uint8_t  pin       = LED_PIN;
  uint8_t  pixelType = LED_KHZ_TYPE;
};
StripSettings_t StripSettings;
