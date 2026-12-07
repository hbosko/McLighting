
// UI speed 0..255  ->  WS2812FX frame delay in ms (SPEED_MAX = slowest, SPEED_MIN = fastest).
uint16_t convertSpeed(uint8_t mcl_speed) {
  float f = 61760.0f * (expf(0.0002336f * (float)mcl_speed) - expf(-0.03181f * (float)mcl_speed));
  f = (float)SPEED_MAX - f;
  if (f < (float)SPEED_MIN) f = (float)SPEED_MIN;
  if (f > (float)SPEED_MAX) f = (float)SPEED_MAX;
  return (uint16_t)f;
}

void strip_save_state_later() {
  strip_state_save_at = (millis() + STRIP_SAVE_DELAY_MS) | 1u;
}

void strip_save_config_later() {
  strip_config_save_at = (millis() + STRIP_SAVE_DELAY_MS) | 1u;
}

static void strip_state_write(Print& out) {
  char name[PALETTE_NAME_LEN] = "";
  if (paletteIsCustom) {
    if (paletteIdx < actual_custom_palette_count) copy_cstr(name, sizeof(name), myCustomPaletteNames[paletteIdx]);
  } else {
    builtin_palette_name(paletteIdx, name, sizeof(name));
  }
  if (name[0] == '\0') copy_cstr(name, sizeof(name), "Unknown");

  JsonOut j(out);
  j.obj();
  j.u(F("mode"),  ws2812fx_mode);
  j.u(F("brt"),   brightness);
  j.u(F("spd"),   ws2812fx_speed);
  j.u(F("r"),     main_color.red);
  j.u(F("g"),     main_color.green);
  j.u(F("b"),     main_color.blue);
  j.u(F("p_idx"), paletteIdx);
  j.s(F("p_typ"), paletteIsCustom ? "c" : "b");
  j.b(F("p_on"),  isCustomPaletteActive);
  j.s(F("p_nm"),  name);
  j.end();
}

bool write_strip_state_FS() {
  const bool ok = fs_write_atomic(strip_state_path, strip_state_write);
  DEBUG_PRINTLN(ok ? F("stripstate.json saved") : F("stripstate.json write failed, old file kept"));
  return ok;
}

bool read_strip_state_FS() {
  File f = LittleFS.open(strip_state_path, "r");
  if (!f) return false;

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    DEBUG_PRINTF_P("stripstate.json parse error: %s\n", err.c_str());
    return false;
  }

  ws2812fx_mode  = (uint8_t)constrain((int)(doc[F("mode")] | (int)ws2812fx_mode), 0, 255);
  brightness     = (uint8_t)constrain((int)(doc[F("brt")]  | (int)brightness),    0, 255);
  ws2812fx_speed = (uint8_t)constrain((int)(doc[F("spd")]  | (int)ws2812fx_speed), 0, 255);
  main_color.red   = (uint8_t)(doc[F("r")] | (int)main_color.red);
  main_color.green = (uint8_t)(doc[F("g")] | (int)main_color.green);
  main_color.blue  = (uint8_t)(doc[F("b")] | (int)main_color.blue);

  const char* typ = doc[F("p_typ")] | "b";
  paletteIsCustom = (typ[0] == 'c');
  paletteIdx      = (uint8_t)constrain((int)(doc[F("p_idx")] | (int)paletteIdx), 0, 255);
  isCustomPaletteActive = doc[F("p_on")] | false;

  const uint8_t limit = paletteIsCustom ? actual_custom_palette_count : BUILTIN_PALETTE_COUNT;
  if (paletteIdx >= limit) { paletteIdx = 0; isCustomPaletteActive = false; }
  return true;
}

void init_strip_state_path() {
  if (!LittleFS.exists(strip_state_path)) {
    write_strip_state_FS();
  } else {
    read_strip_state_FS();
  }
}

void listModesJSON(Print& output) {
  JsonOut j(output);
  j.arr();
  if (strip != nullptr) {
    const uint8_t count = strip->getModeCount();
    for (uint8_t i = 0; i < count; i++) {
      char nm[40];
      strncpy_P(nm, (PGM_P)strip->getModeName(i), sizeof(nm) - 1);
      nm[sizeof(nm) - 1] = '\0';
      j.obj();
      j.u(F("id"), i);
      j.s(F("nm"), nm);
      j.end();
    }
  }
  j.end();
}

void strip_persist_loop() {
  const uint32_t now = millis();

  if (strip_state_save_at != 0 && (int32_t)(now - strip_state_save_at) >= 0) {
    strip_state_save_at = 0;
    if (write_strip_state_FS()) publish_WS("Strip Saved!");
  }
  if (strip_config_save_at != 0 && (int32_t)(now - strip_config_save_at) >= 0) {
    strip_config_save_at = 0;
    if (write_strip_config_FS()) publish_WS("Strip cfg Saved");
  }
}
