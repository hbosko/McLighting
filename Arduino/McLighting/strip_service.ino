
static bool strip_is_off = false;

static inline uint32_t main_color_packed() {
  return ((uint32_t)main_color.red << 16) | ((uint32_t)main_color.green << 8) | (uint32_t)main_color.blue;
}

static bool palette_mode_keeps_background(uint8_t m) {
  return m == FX_MODE_PALETTE_COMET          || m == FX_MODE_PALETTE_COMET_COLOR ||
         m == FX_MODE_PALETTE_COMET_FOX      || m == FX_MODE_PALETTE_FIREWORKS_1D ||
         m == FX_MODE_PALETTE_MULTI_BOUNCE   || m == FX_MODE_PALETTE_BOUNCE_SPARKLE ||
         m == FX_MODE_PALETTE_BOUNCE_FADE;
}

static void strip_apply_colors() {
  WS2812FX::Segment* seg = strip->getSegment(0);
  if (seg == nullptr) return;

  if (isCustomPaletteActive) {
    const uint32_t base = main_color_packed();
    if (!palette_mode_keeps_background(seg->mode)) seg->colors[0] = getActivePaletteColor(0, base);
    seg->colors[1] = getActivePaletteColor(1, 0);
    seg->colors[2] = getActivePaletteColor(2, 0);
  } else {
    seg->colors[0] = main_color_packed();
    seg->colors[1] = 0;
    seg->colors[2] = 0;
  }
}

static void strip_apply_mode() {
  uint8_t m = ws2812fx_mode;
  const uint8_t count = strip->getModeCount();
  if (m >= count) { m = FX_MODE_STATIC; ws2812fx_mode = m; }
  strip->setMode(m);
}

void strip_apply_all() {
  if (strip == nullptr) return;
  strip->setBrightness(brightness);
  strip->setSpeed(convertSpeed(ws2812fx_speed));
  strip_apply_mode();
  strip_apply_colors();
  strip_is_off     = false;
  strip_paint_mode = false;
  strip->start();
  strip->trigger();
}

void strip_service_loop() {
  STRIP_LOCK();

  if (strip_req_rebuild) {
    strip_req_rebuild = false;
    init_Strip();
    strip_req_mode = strip_req_color = strip_req_speed = strip_req_bright = strip_req_on = false;
  }

  if (strip != nullptr) {
    const bool want_off    = strip_req_off;    strip_req_off    = false;
    const bool want_on     = strip_req_on;     strip_req_on     = false;
    const bool want_mode   = strip_req_mode;   strip_req_mode   = false;
    const bool want_color  = strip_req_color;  strip_req_color  = false;
    const bool want_speed  = strip_req_speed;  strip_req_speed  = false;
    const bool want_bright = strip_req_bright; strip_req_bright = false;
    const bool want_show   = strip_req_show;   strip_req_show   = false;

    if (want_off) {
      strip_is_off     = true;
      strip_paint_mode = false;
      strip->stop();                       // clears and shows black
    } else if (want_on || (strip_is_off && (want_mode || want_color))) {
      strip_apply_all();                   // also covers any pending mode/colour/speed/brightness
    } else if (!strip_is_off) {
      bool changed = false;
      if (want_speed)  { strip->setSpeed(convertSpeed(ws2812fx_speed)); changed = true; }
      if (want_bright) { strip->setBrightness(brightness);              changed = true; }
      if (want_color)  { strip_apply_colors();                          changed = true; }
      if (want_mode)   { strip_apply_mode(); strip_apply_colors();      changed = true; }
      if (changed && strip_paint_mode) {
        strip_paint_mode = false;
        strip->resume();
      }
      if (changed) strip->trigger();
    }

    if (want_show && strip_paint_mode && !strip_is_off) strip->show();

    if (!strip_paint_mode && !strip_is_off) strip->service();
  }

  STRIP_UNLOCK();

  strip_persist_loop();
}


bool strip_paint_begin() {
  STRIP_LOCK();
  if (strip == nullptr || strip_is_off) {
    STRIP_UNLOCK();
    return false;
  }
  if (!strip_paint_mode) {
    strip_paint_mode = true;
    strip->pause();
  }
  return true;
}

void strip_paint_end() {
  strip_req_show = true;
  STRIP_UNLOCK();
}
