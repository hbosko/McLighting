const uint8_t save_ticker_state_time = 5;
bool updateFS_strip_state = false;
#define strip_state_path     "/stripstate.json"
#define strip_state_tmp_path "/stripstate.tmp"

struct {
  int mode         = ws2812fx_mode;         // mode?
  int brt          = brightness;            // brightness
  int spd          = ws2812fx_speed;        // ws2812fx_speed
  int p_idx        = paletteIdx;            // paletteIdx
  bool isCustomPal = false;                 // "costom or builtIn"
} WS2812FXStripState;

//#define ws2812fx_mode WS2812FXStripState.mode

void init_strip_state_path(){
  fs_recover(strip_state_tmp_path, strip_state_path);
  if (!LittleFS.exists(strip_state_path)){
    write_strip_state_FS();
  } else {
    DEBUG_PRINTLN("load_Default_strip State!");
    read_strip_state_FS();
  }
}

uint16_t convertSpeed(uint8_t mcl_speed) {
  uint16_t ws2812_speed = 61760 * (exp(0.0002336 * mcl_speed) - exp(-0.03181 * mcl_speed));
  ws2812_speed = SPEED_MAX - ws2812_speed;
  if (ws2812_speed < SPEED_MIN)  ws2812_speed = SPEED_MIN;
  if (ws2812_speed > SPEED_MAX)  ws2812_speed = SPEED_MAX;
  return ws2812_speed;
}


bool write_strip_state_FS(){
  updateFS_strip_state = true;

  WS2812FXStripState.mode        = strip ? (int)strip->getMode() : ws2812fx_mode;
  WS2812FXStripState.brt         = strip ? (int)strip->getBrightness() : brightness;
  WS2812FXStripState.spd         = ws2812fx_speed;
  WS2812FXStripState.p_idx       = paletteIdx;
  WS2812FXStripState.isCustomPal = isCustomPaletteActive;

  const char* p_nm = "Unknown";
  char nameBuffer[32];
  nameBuffer[0] = '\0';

  if (WS2812FXStripState.isCustomPal) {
    if (WS2812FXStripState.p_idx >= 0 && WS2812FXStripState.p_idx < actual_custom_palette_count) {
      p_nm = myCustomPaletteNames[WS2812FXStripState.p_idx];
    }
  } else if (WS2812FXStripState.p_idx >= 0 && WS2812FXStripState.p_idx < BUILTIN_PALETTE_COUNT) {
    strncpy_P(nameBuffer, (PGM_P)pgm_read_ptr(&(BuiltInPalettesNames[WS2812FXStripState.p_idx])), sizeof(nameBuffer) - 1);
    nameBuffer[sizeof(nameBuffer) - 1] = '\0';
    p_nm = nameBuffer;
  }

  File configFile = LittleFS.open(strip_state_tmp_path, "w");
  if (!configFile) {
    DEBUG_PRINTLN(F("Failed to open /stripstate.json for writing!"));
    updateFS_strip_state = false;
    return false;
  }

  configFile.print(F("{\"mode\":"));
  configFile.print(WS2812FXStripState.mode);
  configFile.print(F(",\"brt\":"));
  configFile.print(WS2812FXStripState.brt);
  configFile.print(F(",\"spd\":"));
  configFile.print(WS2812FXStripState.spd);
  configFile.print(F(",\"r\":"));
  configFile.print(main_color.red);
  configFile.print(F(",\"g\":"));
  configFile.print(main_color.green);
  configFile.print(F(",\"b\":"));
  configFile.print(main_color.blue);
  configFile.print(F(",\"p_idx\":"));
  configFile.print(WS2812FXStripState.p_idx);
  configFile.print(F(",\"p_typ\":\""));
  configFile.print(WS2812FXStripState.isCustomPal ? 'c' : 'b');
  configFile.print(F("\",\"p_nm\":\""));
  for (const char* q = p_nm; *q != '\0'; q++) {
    const char c = *q;
    if (c == '"' || c == '\\') configFile.print('\\');
    if ((uint8_t)c < 0x20) continue;
    configFile.print(c);
  }
  const size_t written = configFile.print(F("\"}"));
  configFile.close();

  if (written == 0 || !fs_commit(strip_state_tmp_path, strip_state_path)) {
    DEBUG_PRINTLN(F("stripstate.json write failed, old file kept"));
    LittleFS.remove(strip_state_tmp_path);
    updateFS_strip_state = false;
    return false;
  }

  updateFS_strip_state = false;
  return true;
}


bool read_strip_state_FS() {
  updateFS_strip_state = true;
  if (LittleFS.exists(strip_state_path)) {
    DEBUG_PRINTLN("Reading stripSTATE config file... ");
    File configFile = LittleFS.open(strip_state_path, "r");
    if (configFile) {
      DEBUG_PRINT("Opened!");

      JsonDocument json_load_stripstate;
      DeserializationError error = deserializeJson(json_load_stripstate, configFile);
      DEBUG_PRINTLN("Config: ");
      if (!error) {
        DEBUG_PRINTLN("stripstate_path Parsed!");

        WS2812FXStripState.mode       = constrain(json_load_stripstate[F("mode")]  | (int)ws2812fx_mode,  0, 255);
        WS2812FXStripState.brt        = constrain(json_load_stripstate[F("brt")]   | (int)brightness,     0, 255);
        WS2812FXStripState.spd        = constrain(json_load_stripstate[F("spd")]   | (int)ws2812fx_speed, 0, 255);
        WS2812FXStripState.p_idx      = constrain(json_load_stripstate[F("p_idx")] | (int)paletteIdx,     0, 255);

        main_color.red                = constrain(json_load_stripstate[F("r")] | (int)main_color.red,   0, 255);
        main_color.green              = constrain(json_load_stripstate[F("g")] | (int)main_color.green, 0, 255);
        main_color.blue               = constrain(json_load_stripstate[F("b")] | (int)main_color.blue,  0, 255);
        
        const char* palType            = json_load_stripstate[F("p_typ")] | "b";
        WS2812FXStripState.isCustomPal = (palType[0] == 'c');

        paletteIdx                    = WS2812FXStripState.p_idx;
        ws2812fx_mode                 = WS2812FXStripState.mode;
        brightness                    = WS2812FXStripState.brt;
        ws2812fx_speed                = WS2812FXStripState.spd;
        
        isCustomPaletteActive = WS2812FXStripState.isCustomPal;

        if (isCustomPaletteActive && paletteIdx >= actual_custom_palette_count) {
          isCustomPaletteActive = false;
          WS2812FXStripState.isCustomPal = false;
        }

          if (strip) {
            strip->setMode(WS2812FXStripState.mode);
            strip->setSpeed(convertSpeed(WS2812FXStripState.spd));
            strip->setBrightness(WS2812FXStripState.brt);
            strip->setColor(main_color.red, main_color.green, main_color.blue);
            
            strip->trigger();

            Mode = SETCOLOR; 
          }

          configFile.close();
          updateFS_strip_state = false;
          return true;
      } else {
        DEBUG_PRINTLN("Failed to load stripstate_path json config!");
        configFile.close();
      }
    }
  }
  updateFS_strip_state = false;
  return false;
}


void listModesJSON(Print& output) {
  JsonDocument doc;
  JsonArray root = doc.to<JsonArray>();

  if (strip) {
    for (uint8_t i = 0; i < strip->getModeCount(); i++) {
      JsonObject object = root.add<JsonObject>();
      object[F("id")]   = i;
      object[F("nm")]   = strip->getModeName(i);
    }
  }
  serializeJson(doc, output);
}

void strip_status_json(Print& output) {
  const int mode = strip ? (int)strip->getMode() : (int)ws2812fx_mode;
  const int brt  = strip ? (int)strip->getBrightness() : (int)brightness;

  const char* p_nm = "Unknown";
  char nameBuffer[32];
  nameBuffer[0] = '\0';

  if (isCustomPaletteActive) {
    if (paletteIdx >= 0 && paletteIdx < actual_custom_palette_count) p_nm = myCustomPaletteNames[paletteIdx];
  } else if (paletteIdx >= 0 && paletteIdx < BUILTIN_PALETTE_COUNT) {
    strncpy_P(nameBuffer, (PGM_P)pgm_read_ptr(&(BuiltInPalettesNames[paletteIdx])), sizeof(nameBuffer) - 1);
    nameBuffer[sizeof(nameBuffer) - 1] = '\0';
    p_nm = nameBuffer;
  }

  output.print(F("{\"mode\":"));
  output.print(mode);
  output.print(F(",\"brt\":"));
  output.print(brt);
  output.print(F(",\"spd\":"));
  output.print(ws2812fx_speed);
  output.print(F(",\"r\":"));
  output.print(main_color.red);
  output.print(F(",\"g\":"));
  output.print(main_color.green);
  output.print(F(",\"b\":"));
  output.print(main_color.blue);
  output.print(F(",\"p_idx\":"));
  output.print(paletteIdx);
  output.print(F(",\"p_typ\":\""));
  output.print(isCustomPaletteActive ? 'c' : 'b');
  output.print(F("\",\"p_nm\":\""));
  for (const char* q = p_nm; *q; q++) {
    if (*q == '"' || *q == '\\') output.print('\\');
    if ((uint8_t)*q < 0x20) continue;
    output.print(*q);
  }
  output.print(F("\",\"cnt\":"));
  output.print(strip ? strip->numPixels() : 0);
  output.print('}');
}

#ifdef ENABLE_webSockets

void send_strip_state_ws(AsyncWebSocketClient* client) {
  if (client == nullptr) return;

  char buf[224];
  struct BufSink : Print {
    char* b; size_t cap; size_t len;
    BufSink(char* p, size_t c) : b(p), cap(c), len(0) {}
    size_t write(uint8_t ch) override { if (len + 1 >= cap) return 0; b[len++] = (char)ch; return 1; }
    size_t write(const uint8_t* d, size_t n) override {
      const size_t room = cap - 1 - len;
      if (n > room) n = room;
      memcpy(b + len, d, n); len += n; return n;
    }
  } sink(buf, sizeof(buf));

  strip_status_json(sink);
  buf[sink.len] = '\0';
  client->text(buf, sink.len);
}
#endif
