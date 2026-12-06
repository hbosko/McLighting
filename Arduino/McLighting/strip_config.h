void Trigger_Save_Config() {
  triggerSaveStripConfig = true; 
}

void Trigger_Save_State() {
  triggerSaveStripState = true; 
}

bool updateFS_strip_config = false;
const uint8_t save_ticker_config_time = 5;

#define strip_config_path     "/stripconfig.json"
#define strip_config_tmp_path "/stripconfig.tmp"

struct {
  uint16_t stripSize  = NUMLEDS;
  uint8_t RGBOrder    = NEO_GRB;
  uint8_t pin         = LED_PIN;
  uint8_t pixelType   = LED_KHZ_TYPE;
  bool udpMaster      = false;
  bool udpReciever    = false;
} WS2812FXStripSettings;


#ifdef CUSTOM_WS2812FX_ANIMATIONS
  #include "custom_ws2812fx_animations.h"
#endif

void write_strip_config_FS(void){
  updateFS_strip_config = true;

  File configFile = LittleFS.open(strip_config_tmp_path, "w");
  if (!configFile) {
    DEBUG_PRINTLN(F("Failed to open /stripconfig.json for writing!"));
    updateFS_strip_config = false;
    return;
  }

  configFile.print(F("{\"count\":"));
  configFile.print(WS2812FXStripSettings.stripSize);
  configFile.print(F(",\"rgb\":"));
  configFile.print(WS2812FXStripSettings.RGBOrder);
  configFile.print(F(",\"pin\":"));
  configFile.print(WS2812FXStripSettings.pin);
  configFile.print(F(",\"khz\":"));
  configFile.print(WS2812FXStripSettings.pixelType);
  configFile.print(F(",\"udp_mode\":\""));
  #ifdef ENABLE_UDP
    configFile.print(udp_mode_str());
  #else
    configFile.print(F("off"));
  #endif
  configFile.print(F("\",\"udp_m\":"));
  configFile.print(WS2812FXStripSettings.udpMaster ? "true" : "false");
  configFile.print(F(",\"udp_r\":"));
  configFile.print(WS2812FXStripSettings.udpReciever ? "true" : "false");
  const size_t written = configFile.print('}');
  configFile.close();

  if (written == 0 || !fs_commit(strip_config_tmp_path, strip_config_path)) {
    DEBUG_PRINTLN(F("stripconfig.json write failed, old file kept"));
    LittleFS.remove(strip_config_tmp_path);
  }

  updateFS_strip_config = false;

}

bool read_strip_config_FS(void) {
  updateFS_strip_config = true;
  if (LittleFS.exists(strip_config_path)) {
    DEBUG_PRINTLN("Reading read_strip_config_FS file... ");
    File configFile = LittleFS.open(strip_config_path, "r");
    if (configFile) {
      DEBUG_PRINTLN("Opened!");

      JsonDocument json;
      DeserializationError error = deserializeJson(json, configFile);
      configFile.close();

      DEBUG_PRINTLN("stripconfig.json: ");
      if (!error) {
        DEBUG_PRINTLN("Parsed successfully!");

        WS2812FXStripSettings.stripSize   = json[F("count")] | NUMLEDS;
        WS2812FXStripSettings.RGBOrder    = json[F("rgb")]   | NEO_GRB;
        WS2812FXStripSettings.pin         = json[F("pin")]   | LED_PIN;
        WS2812FXStripSettings.pixelType   = json[F("khz")]   | LED_KHZ_TYPE;
        WS2812FXStripSettings.udpMaster   = json[F("udp_m")] | false;
        WS2812FXStripSettings.udpReciever = json[F("udp_r")] | false;

        // npr. if (json[F("udp_mode")] == "listen") Udp_mode = UDP_MODE_LISTEN;

        updateFS_strip_config = false;
        return true;
      } else {
        DEBUG_PRINTLN("Failed to load json config!");
      }
    } else {
      DEBUG_PRINTLN("Failed to open /stripconfig.json");
    }
  } else {
    DEBUG_PRINTLN("Couldn't find stripconfig.json, using defaults.");
  }
  
  updateFS_strip_config = false;
  return false;
}

void init_strip_config_path(){
  fs_recover(strip_config_tmp_path, strip_config_path);
  if (!LittleFS.exists(strip_config_path)){
    write_strip_config_FS();
  } else {
    DEBUG_PRINTLN("load_strip Config!");
    read_strip_config_FS();
  }
}

void init_Strip() {

  if (WS2812FXStripSettings.stripSize == 0)    WS2812FXStripSettings.stripSize = 1;
  if (WS2812FXStripSettings.stripSize > MAX_LEDS) WS2812FXStripSettings.stripSize = MAX_LEDS;

  uint16_t stripSize = WS2812FXStripSettings.stripSize;
  uint8_t RGBOrder   = WS2812FXStripSettings.RGBOrder;
  uint8_t pin        = WS2812FXStripSettings.pin;
  uint8_t pixelType  = WS2812FXStripSettings.pixelType;

  if (strip) {
    delete strip;
    strip = nullptr;
  }

  if (pixelType == 1) {
    strip = new WS2812FX(stripSize, pin, RGBOrder + NEO_KHZ400);
    DEBUG_PRINTLN("pixelType NEO_KHZ400 !");
  }
  else {
    strip = new WS2812FX(stripSize, pin, RGBOrder + NEO_KHZ800);
    DEBUG_PRINTLN("pixelType NEO_KHZ800 !");
  }

  if (strip == nullptr) {
    DEBUG_PRINTF_P("Not enough RAM for %u LEDs, using %u\n", stripSize, (unsigned)MAX_LEDS_FALLBACK);
    strip = new WS2812FX(MAX_LEDS_FALLBACK, pin, RGBOrder + NEO_KHZ800);
    if (strip == nullptr) {
      DEBUG_PRINTLN(F("strip allocation failed"));
      return;
    }
    stripSize = MAX_LEDS_FALLBACK;
    WS2812FXStripSettings.stripSize = MAX_LEDS_FALLBACK;
  }

  {
    strip->init();
    strip->setBrightness(brightness);
    strip->setSpeed(convertSpeed(ws2812fx_speed));
    strip->setColor(main_color.red, main_color.green, main_color.blue);
    
    strip->setOptions(0, GAMMA);  

    #ifdef CUSTOM_WS2812FX_ANIMATIONS
      strip->setCustomMode(0, F("Fire 2012"), myCustomEffect);
      strip->setCustomMode(1, F("Fireworks"), myCustomEffect2);
    #endif

    strip->start();
    //  init_strip_state_path();
  }

  if(Mode != HOLD) Mode = SET_MODE;
}
