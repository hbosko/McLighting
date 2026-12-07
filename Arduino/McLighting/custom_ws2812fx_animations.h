#pragma once

static inline uint8_t fx_qadd8(uint8_t a, uint8_t b) { const uint16_t t = (uint16_t)a + b; return t > 255 ? 255 : (uint8_t)t; }
static inline uint8_t fx_qsub8(uint8_t a, uint8_t b) { return a > b ? (uint8_t)(a - b) : 0; }
static inline uint8_t fx_rand8()                     { return (uint8_t)random(256); }
static inline uint8_t fx_rand8(uint8_t lim)          { return lim ? (uint8_t)random(lim) : 0; }
static inline uint16_t fx_rand16(uint16_t lo, uint16_t hi) { return (uint16_t)random(lo, hi); }

static void fx_heat_color(uint8_t temperature, uint8_t& r, uint8_t& g, uint8_t& b) {
  const uint8_t t192   = (uint8_t)(((uint16_t)temperature * 191) / 255);
  uint8_t heatramp     = (uint8_t)((t192 & 0x3F) << 2);      // 0..252
  if (t192 & 0x80)      { r = 255; g = 255; b = heatramp; }
  else if (t192 & 0x40) { r = 255; g = heatramp; b = 0; }
  else                  { r = heatramp; g = 0; b = 0; }
}

#define COOLING  55
#define SPARKING 120
bool gReverseDirection = false;

static uint8_t*  fire_heat     = nullptr;
static uint16_t  fire_heat_len = 0;

static void fire_heat_resize(uint16_t n) {
  if (n == fire_heat_len && fire_heat != nullptr) return;
  free(fire_heat);
  fire_heat     = (uint8_t*)calloc(n, 1);
  fire_heat_len = (fire_heat != nullptr) ? n : 0;
}

static void Fire2012() {
  if (strip == nullptr) return;
  const uint16_t n = strip->getLength();
  fire_heat_resize(n);
  if (fire_heat == nullptr || n < 3) return;

  for (uint16_t i = 0; i < n; i++) {
    fire_heat[i] = fx_qsub8(fire_heat[i], fx_rand8((uint8_t)(((COOLING * 10) / n) + 2)));
  }
  for (uint16_t k = n - 1; k >= 2; k--) {
    fire_heat[k] = (uint8_t)((fire_heat[k - 1] + fire_heat[k - 2] + fire_heat[k - 2]) / 3);
  }
  if (fx_rand8() < SPARKING) {
    const uint8_t y = fx_rand8(7);
    fire_heat[y] = fx_qadd8(fire_heat[y], (uint8_t)random(160, 255));
  }
  for (uint16_t j = 0; j < n; j++) {
    uint8_t r, g, b;
    fx_heat_color(fire_heat[j], r, g, b);
    const uint16_t px = gReverseDirection ? (uint16_t)((n - 1) - j) : j;
    strip->setPixelColor(px, r, g, b);
  }
}

uint16_t myCustomEffect() {
  Fire2012();
  const uint16_t n = (strip != nullptr && strip->getLength() > 0) ? strip->getLength() : 1;
  const uint16_t d = strip != nullptr ? (uint16_t)(strip->getSpeed() / n) : 20;
  return d < 2 ? 2 : d;
}

// ---- Fireworks -----------
#define NUM_SPARKS 62
static float sparkPos[NUM_SPARKS];
static float sparkVel[NUM_SPARKS];
static float sparkCol[NUM_SPARKS];
static float flarePos;
static float flareVel;
static float flareBrightness;
static float dying_gravity;
static int   nSparks = 0;
static const float gravity = -.004f;

enum FireworkState { LAUNCH_INIT, FLYING, EXPLOSION_INIT, EXPLODING, BREAK_BETWEEN };
static FireworkState fireworkStep = LAUNCH_INIT;
static unsigned long breakStartTime = 0;
static unsigned long breakDuration  = 0;

static void runFlareFrame() {
  strip->clear();
  const float maxPos = (float)(strip->getLength() - 1);

  for (int i = 0; i < 5; i++) {
    sparkPos[i] += sparkVel[i];
    sparkPos[i]  = constrain(sparkPos[i], 0.0f, maxPos);
    sparkVel[i] += gravity;
    sparkCol[i] += -.8f;
    sparkCol[i]  = constrain(sparkCol[i], 0.0f, 255.0f);
    uint8_t r, g, b;
    fx_heat_color((uint8_t)sparkCol[i], r, g, b);
    strip->setPixelColor((uint16_t)sparkPos[i], r, g, b);
  }

  if (flarePos >= 0.0f && flarePos <= maxPos) strip->setPixelColor((uint16_t)flarePos, 0, 0, (uint8_t)(flareBrightness * 255));

  flarePos        += flareVel;
  flareVel        += gravity;
  flareBrightness *= .985f;
}

static void runExplodeFrame() {
  strip->clear();
  const float c1 = 120;
  const float c2 = 50;
  const float maxPos = (float)(strip->getLength() - 1);

  for (int i = 0; i < nSparks; i++) {
    sparkPos[i] += sparkVel[i];
    sparkPos[i]  = constrain(sparkPos[i], 0.0f, maxPos);
    sparkVel[i] += dying_gravity;
    sparkCol[i] *= .99f;
    sparkCol[i]  = constrain(sparkCol[i], 0.0f, 255.0f);

    const uint16_t px = (uint16_t)sparkPos[i];
    if (sparkCol[i] > c1)      strip->setPixelColor(px, 255, 255, (uint8_t)((255 * (sparkCol[i] - c1)) / (255 - c1)));
    else if (sparkCol[i] < c2) strip->setPixelColor(px, (uint8_t)((255 * sparkCol[i]) / c2), 0, 0);
    else                       strip->setPixelColor(px, 255, (uint8_t)((255 * (sparkCol[i] - c2)) / (c1 - c2)), 0);
  }
  dying_gravity *= .995f;
}

uint16_t myCustomEffect2() {
  if (strip == nullptr) return 100;

  switch (fireworkStep) {
    case LAUNCH_INIT:
      flarePos        = 0;
      flareVel        = (float)fx_rand16(50, 90) / 100.0f;
      flareBrightness = 1.0f;
      for (int i = 0; i < 5; i++) {
        sparkPos[i] = 0;
        sparkVel[i] = ((float)fx_rand8() / 255.0f) * (flareVel / 5.0f);
        sparkCol[i] = constrain(sparkVel[i] * 1000.0f, 0.0f, 255.0f);
      }
      fireworkStep = FLYING;
      break;

    case FLYING:
      if (flareVel >= -.2f) runFlareFrame();
      else                  fireworkStep = EXPLOSION_INIT;
      break;

    case EXPLOSION_INIT:
      nSparks = (int)(flarePos / 2);
      if (nSparks > NUM_SPARKS) nSparks = NUM_SPARKS;
      if (nSparks < 1)          nSparks = 1;
      for (int i = 0; i < nSparks; i++) {
        sparkPos[i] = flarePos;
        sparkVel[i] = ((float)fx_rand16(0, 20000) / 10000.0f) - 1.0f;
        sparkCol[i] = constrain(fabsf(sparkVel[i]) * 500.0f, 0.0f, 255.0f);
        sparkVel[i] *= flarePos / (float)strip->getLength();
      }
      sparkCol[0]  = 255;
      dying_gravity = gravity;
      fireworkStep  = EXPLODING;
      break;

    case EXPLODING:
      if (sparkCol[0] > (50.0f / 128.0f)) {
        runExplodeFrame();
      } else {
        strip->clear();
        breakStartTime = millis();
        breakDuration  = fx_rand16(1000, 4000);
        fireworkStep   = BREAK_BETWEEN;
      }
      break;

    case BREAK_BETWEEN:
      if (millis() - breakStartTime >= breakDuration) fireworkStep = LAUNCH_INIT;
      break;
  }
  return 25;
}
