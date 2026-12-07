// ---------------------------------------------------------------------------
// Command parser shared by WebSocket, UDP and MQTT.
//
//   #RRGGBB        main colour, keeps the running effect   (a palette is switched off)
//   *RRGGBB        main colour + static mode
//   /<n>           effect number n
//   ?<0..255>      speed            %<0..255>   brightness
//   p<n> / c<n>    built-in / custom palette n
//   =<name>        legacy named effects (mapped to WS2812FX modes)
//   !LLRRGGBB      single LED       +LLRRGGBB+LLRRGGBB...   several LEDs
//   RSSEERRGGBB... LED range(s)
//   $              send the device info          ESP-reboot / ESP-rbt   reboot
//
// ---------------------------------------------------------------------------

static bool parse_hex_digits(const char* s, uint8_t n, uint32_t& out) {
  uint32_t v = 0;
  for (uint8_t i = 0; i < n; i++) {
    const char c = s[i];
    uint8_t d;
    if (c >= '0' && c <= '9')      d = c - '0';
    else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
    else return false;
    v = (v << 4) | d;
  }
  out = v;
  return true;
}

static bool parse_dec2(const char* s, uint8_t& out) {
  if (s[0] < '0' || s[0] > '9' || s[1] < '0' || s[1] > '9') return false;
  out = (uint8_t)((s[0] - '0') * 10 + (s[1] - '0'));
  return true;
}

// "RRGGBB" (strtol style: shorter values are accepted)
static bool parse_color(const char* s, uint32_t& rgb) {
  char* end = nullptr;
  const unsigned long v = strtoul(s, &end, 16);
  if (end == s) return false;
  rgb = (uint32_t)(v & 0xFFFFFF);
  return true;
}

static void set_main_color(uint32_t rgb) {
  main_color.red   = (uint8_t)(rgb >> 16);
  main_color.green = (uint8_t)(rgb >> 8);
  main_color.blue  = (uint8_t)rgb;
}

static void select_palette(uint8_t idx, bool custom) {
  paletteIdx            = idx;
  paletteIsCustom       = custom;
  isCustomPaletteActive = true;
  if (ws2812fx_mode == FX_MODE_STATIC) ws2812fx_mode = FX_MODE_PALETTE_STATIC;
  strip_req_mode  = true;
  strip_req_color = true;
}

static void paint_one(const char* s) { // s -> "LLRRGGBB"
  uint8_t led;
  uint32_t rgb;
  if (!parse_dec2(s, led) || !parse_hex_digits(s + 2, 6, rgb)) return;
  if (led >= strip->numPixels()) return;               // was `<=`: wrote one past the end
  strip->setPixelColor(led, (uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb);
}

static void paint_leds(const char* payload) { // '!' or '+' payload
  if (!strip_paint_begin()) return;
  const char* p = payload;
  while (*p != '\0') {
    if (*p == '!' || *p == '+') { p++; continue; }
    paint_one(p);
    p = strchr(p, '+'); // next token, tokens are separated by '+'
    if (p == nullptr) break;
  }
  strip_paint_end();
}

static void paint_ranges(const char* payload) { // "RSSEErrggbbRSSEErrggbb..."
  if (!strip_paint_begin()) return;
  const char* p = payload;
  while (*p != '\0') {
    if (*p == 'R') { p++; continue; }
    uint8_t first, last;
    uint32_t rgb;
    if (parse_dec2(p, first) && parse_dec2(p + 2, last) && parse_hex_digits(p + 4, 6, rgb)) {
      const uint16_t n = strip->numPixels();
      for (uint16_t i = first; i <= last && i < n; i++) {
        strip->setPixelColor(i, (uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb);
      }
    }
    p = strchr(p, 'R');
    if (p == nullptr) break;
  }
  strip_paint_end();
}


static bool legacy_named_mode(const char* name) {
  struct Named { const char* name; uint8_t mode; };
  static const Named table[] = {
    { "all", FX_MODE_STATIC },                 { "wipe", FX_MODE_COLOR_WIPE },
    { "rainbowCycle", FX_MODE_RAINBOW_CYCLE }, { "rainbow", FX_MODE_RAINBOW },
    { "theaterchaseRainbow", FX_MODE_THEATER_CHASE_RAINBOW },
    { "theaterchase", FX_MODE_THEATER_CHASE }, { "twinkleRandom", FX_MODE_TWINKLE_RANDOM },
    { "tv", FX_MODE_FIRE_FLICKER }
  };
  if (strncmp(name, "off", 3) == 0) {
    strip_req_off = true;
    return true;
  }
  for (const Named& n : table) {
    if (strncmp(name, n.name, strlen(n.name)) == 0) {
      ws2812fx_mode = n.mode;
      strip_req_mode = true;
      strip_req_on   = true;
      return true;
    }
  }
  return false;
}

void CheckPayload(const char* payload, size_t len) {
  if (payload == nullptr || len == 0) return;

  if (strcmp(payload, "ESP-reboot") == 0 || (len >= 7 && strncmp(payload, "ESP-rbt", 7) == 0)) {
    DEBUG_PRINTLN(F("Reboot via WS/UDP/MQTT"));
    esp_reboot = true;
    return;
  }

  #ifdef ENABLE_UDP
    if (UdpSettings.udpMaster && payload[0] != '$' && payload[0] != '~') {
      if (millis() - udp_last_send > UDP_RELAY_MIN_MS) {
        sendUdpUnicastToGroup(payload, len);
      }
    }
  #endif

  switch (payload[0]) {
    case '#': {
      uint32_t rgb;
      if (!parse_color(payload + 1, rgb)) return;
      set_main_color(rgb);
      isCustomPaletteActive = false;
      if (ws2812fx_mode == FX_MODE_PALETTE_STATIC) {
        ws2812fx_mode = FX_MODE_STATIC;
        strip_req_mode = true;
      }
      strip_req_color = true;
      strip_save_state_later();
      break;
    }

    case '*': {
      uint32_t rgb;
      if (!parse_color(payload + 1, rgb)) return;
      set_main_color(rgb);
      isCustomPaletteActive = false;
      ws2812fx_mode  = FX_MODE_STATIC;
      strip_req_mode  = true;
      strip_req_color = true;
      strip_req_on    = true;
      strip_save_state_later();
      break;
    }

    case '?':
      ws2812fx_speed = (uint8_t)constrain(strtol(payload + 1, nullptr, 10), 0L, 255L);
      strip_req_speed = true;
      strip_save_state_later();
      break;

    case '%':
      brightness = (uint8_t)constrain(strtol(payload + 1, nullptr, 10), 0L, 255L);
      strip_req_bright = true;
      strip_save_state_later();
      break;

    case '/':
      ws2812fx_mode = (uint8_t)constrain(strtol(payload + 1, nullptr, 10), 0L, 255L);
      strip_req_mode = true;
      strip_req_on   = true;
      strip_save_state_later();
      publish_WS(notify_OK);
      break;

    case 'p': {
      const long idx = strtol(payload + 1, nullptr, 10);
      if (idx < 0 || idx >= (long)BUILTIN_PALETTE_COUNT) { DEBUG_PRINTLN(F("palette: bad built-in index")); return; }
      select_palette((uint8_t)idx, false);
      strip_save_state_later();
      break;
    }

    case 'c': {
      const long idx = strtol(payload + 1, nullptr, 10);
      if (idx < 0 || idx >= (long)actual_custom_palette_count) { DEBUG_PRINTLN(F("palette: bad custom index")); return; }
      select_palette((uint8_t)idx, true);
      strip_save_state_later();
      break;
    }

    case '=':
      if (legacy_named_mode(payload + 1)) {
        strip_save_state_later();
        publish_WS(notify_OK);
      }
      break;

    case '!':
    case '+':
      paint_leds(payload);
      publish_WS(notify_OK);
      break;

    case 'R':
      paint_ranges(payload);
      publish_WS(notify_OK);
      break;

    case '$':
      ws_info_req = true;
      break;

    default:
      break;
  }
}
