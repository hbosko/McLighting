
StripSettings_t strip_last_good;
bool            strip_last_good_valid = false;

bool strip_valid_rgb_order(uint8_t v) {
  return v == NEO_RGB || v == NEO_RBG || v == NEO_GRB || v == NEO_GBR || v == NEO_BRG || v == NEO_BGR;
}

bool strip_valid_pin(int pin) {
  if (pin < 0 || pin > 48) return false;
#if defined(ESP8266)
  return pin <= 5 || (pin >= 12 && pin <= 16);
#else
  return pin < SOC_GPIO_PIN_COUNT;
#endif
}

bool strip_parse_rgb_order(const char* s, uint8_t& out) {
  if (s == nullptr || s[0] == '\0') return false;
  struct Map { const char* name; uint8_t val; };
  static const Map map[] = {
    { "grb", NEO_GRB }, { "gbr", NEO_GBR }, { "rgb", NEO_RGB },
    { "rbg", NEO_RBG }, { "brg", NEO_BRG }, { "bgr", NEO_BGR }
  };
  for (const Map& m : map) {
    if (strcasecmp(s, m.name) == 0) { out = m.val; return true; }
  }
  char* end = nullptr;
  const long v = strtol(s, &end, 10);
  if (end != s && *end == '\0' && v >= 0 && v <= 255 && strip_valid_rgb_order((uint8_t)v)) {
    out = (uint8_t)v;
    return true;
  }
  return false;
}

static void strip_config_write(Print& out) {
  JsonOut j(out);
  j.obj();
  j.u(F("count"), StripSettings.stripSize);
  j.u(F("rgb"),   StripSettings.RGBOrder);
  j.u(F("pin"),   StripSettings.pin);
  j.u(F("type"),  StripSettings.pixelType);     // 1 = 400 kHz, 2 = 800 kHz (the key the web UI reads)
  j.end();
}

bool write_strip_config_FS() {
  const bool ok = fs_write_atomic(strip_config_path, strip_config_write);
  DEBUG_PRINTLN(ok ? F("stripconfig.json saved") : F("stripconfig.json write failed, old file kept"));
  return ok;
}

bool read_strip_config_FS() {
  File f = LittleFS.open(strip_config_path, "r");
  if (!f) return false;

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    DEBUG_PRINTF_P("stripconfig.json parse error: %s\n", err.c_str());
    return false;
  }

  StripSettings_t s; 
  const int count = doc[F("count")] | (int)s.stripSize;
  const int rgb   = doc[F("rgb")]   | (int)s.RGBOrder;
  const int pin   = doc[F("pin")]   | (int)s.pin;
  const int type  = doc[F("type")]  | (int)(doc[F("khz")] | (int)s.pixelType);

  if (count >= 1 && count <= (int)STRIP_MAX_LEDS) s.stripSize = (uint16_t)count;
  if (rgb >= 0 && rgb <= 255 && strip_valid_rgb_order((uint8_t)rgb)) s.RGBOrder = (uint8_t)rgb;
  if (strip_valid_pin(pin)) s.pin = (uint8_t)pin;
  if (type == 1 || type == 2) s.pixelType = (uint8_t)type;

  StripSettings = s;
  return true;
}

void init_strip_config_path() {
  if (!LittleFS.exists(strip_config_path)) {
    write_strip_config_FS();
  } else {
    read_strip_config_FS();
  }
}


static uint32_t strip_largest_free_block() {
#if defined(ESP8266)
  return ESP.getMaxFreeBlockSize();
#else
  return ESP.getMaxAllocHeap();
#endif
}

static bool strip_create(const StripSettings_t& s) {
  const uint32_t need = (uint32_t)s.stripSize * 3u + 2048u + 4096u;
  if (strip_largest_free_block() < need) {
    DEBUG_PRINTF_P("strip: %u LEDs need %u B, largest free block is %u B\n",
                   (unsigned)s.stripSize, (unsigned)need, (unsigned)strip_largest_free_block());
    return false;
  }

  const neoPixelType type = (neoPixelType)(s.RGBOrder + ((s.pixelType == 1) ? NEO_KHZ400 : NEO_KHZ800));
  strip = new (std::nothrow) WS2812FX(s.stripSize, s.pin, type);
  if (strip == nullptr) return false;

  strip->init();
  if (strip->getLength() != s.stripSize) {
    delete strip;
    strip = nullptr;
    return false;
  }
  strip->setOptions(0, GAMMA);

#ifdef CUSTOM_WS2812FX_ANIMATIONS
  strip->setCustomMode(0, F("Fire 2012"), myCustomEffect);
  strip->setCustomMode(1, F("Fireworks"), myCustomEffect2);
#endif
  return true;
}


void init_Strip() {
  if (strip != nullptr) {
    strip->stop();
    delete strip;
    strip = nullptr;
  }

  if (!strip_create(StripSettings)) {
    publish_WS("Strip: out of memory, config reverted");
    StripSettings = strip_last_good_valid ? strip_last_good : StripSettings_t();
    if (!strip_create(StripSettings)) {
      StripSettings_t def;
      def.stripSize = 30;
      StripSettings = def;
      if (!strip_create(StripSettings)) return;
    }
    strip_save_config_later();
  }
  strip_last_good       = StripSettings;
  strip_last_good_valid = true;

  strip_paint_mode = false;
  strip_apply_all();
}
