#pragma once
// Custom (user editable) palettes, stored in /palette.json.

constexpr uint8_t MAX_CUSTOM_PALETTES = 20;
constexpr uint8_t PALETTE_NAME_LEN    = 32;

uint32_t myCustomPalettes[MAX_CUSTOM_PALETTES][3];
char     myCustomPaletteNames[MAX_CUSTOM_PALETTES][PALETTE_NAME_LEN];
uint8_t  actual_custom_palette_count = 0;

// Used by src/WS2812FX/modes.cpp (extern) - keep the signature.
uint32_t getCustomPaletteColor(int pIdx, int colorIdx) {
  if (pIdx < 0 || pIdx >= actual_custom_palette_count) return 0;
  if (colorIdx < 0 || colorIdx > 2) return 0;
  return myCustomPalettes[pIdx][colorIdx];
}

uint32_t getActivePaletteColor(uint8_t c, uint32_t fallback) {
  if (!isCustomPaletteActive || c > 2) return fallback;
  if (paletteIsCustom) {
    if (paletteIdx >= actual_custom_palette_count) return fallback;
    return myCustomPalettes[paletteIdx][c];
  }
  if (paletteIdx >= BUILTIN_PALETTE_COUNT) return fallback;
  return builtin_palette_color(paletteIdx, c);
}

// "#RRGGBB" into out[8]
static inline void write_hex_color(char* out, uint32_t c) {
  snprintf(out, 8, "#%06lX", (unsigned long)(c & 0xFFFFFF));
}
