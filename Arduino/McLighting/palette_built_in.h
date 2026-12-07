#pragma once

const char BuiltInPaletteNames[] PROGMEM =
  "Neon Rage\0Deep Anger\0Chill Out\0Sunset\0Cyberpunk\0Forest\0Synthwave\0Toxic Waste\0"
  "Ice Kingdom\0Volcano\0Miami Vice\0Matrix Code\0Candy Shop\0Deep Ocean\0Halloween\0Aurora\0"
  "Gold Rush\0Arcade\0Space Warp\0Zen Garden";

const uint32_t BuiltInPalettes[][3] PROGMEM = {
  {0xFF0055, 0x00FFCC, 0x9900FF}, // 0: Neon Rage
  {0x110000, 0xFF0000, 0x330000}, // 1: Deep Anger
  {0x0055FF, 0x00FF88, 0x001133}, // 2: Chill Out
  {0xFF4500, 0xFF8C00, 0xFFD700}, // 3: Sunset
  {0x00F0FF, 0xFF007F, 0x7B00FF}, // 4: Cyberpunk
  {0x004B23, 0x38B000, 0x007200}, // 5: Forest
  {0xF000FF, 0x0018FF, 0xFF00B4}, // 6: Synthwave
  {0x00FF00, 0x7FFF00, 0x1A3300}, // 7: Toxic Waste
  {0xE0FFFF, 0x00FFFF, 0x4682B4}, // 8: Ice Kingdom
  {0xFF0000, 0xFF7F00, 0x4A0000}, // 9: Volcano
  {0xFF1493, 0x00EEEE, 0xFFC0CB}, // 10: Miami Vice
  {0x00FF00, 0x003300, 0x00AF00}, // 11: Matrix Code
  {0xFF69B4, 0xBA55D3, 0x00FFFF}, // 12: Candy Shop
  {0x000080, 0x008080, 0x000033}, // 13: Deep Ocean
  {0xFF8C00, 0x4B0082, 0x000000}, // 14: Halloween
  {0x00FF88, 0x00FFCC, 0x6A0DAD}, // 15: Aurora
  {0xD4AF37, 0x8B6508, 0xFFDF00}, // 16: Gold Rush
  {0xFF0000, 0x0000FF, 0xFFFF00}, // 17: Arcade
  {0x4B0082, 0xFF00FF, 0x000011}, // 18: Space Warp
  {0x556B2F, 0x8FBC8F, 0xD2B48C}  // 19: Zen Garden
};

constexpr uint8_t BUILTIN_PALETTE_COUNT = sizeof(BuiltInPalettes) / sizeof(BuiltInPalettes[0]);

// Copies name number `idx` out of the blob. Returns false when idx is out of range.
static inline bool builtin_palette_name(uint8_t idx, char* out, size_t out_len) {
  if (out == nullptr || out_len == 0) return false;
  out[0] = '\0';
  if (idx >= BUILTIN_PALETTE_COUNT) return false;
  PGM_P p = BuiltInPaletteNames;
  for (uint8_t i = 0; i < idx; i++) p += strlen_P(p) + 1;
  strncpy_P(out, p, out_len - 1);
  out[out_len - 1] = '\0';
  return true;
}

static inline uint32_t builtin_palette_color(uint8_t idx, uint8_t c) {
  if (idx >= BUILTIN_PALETTE_COUNT || c > 2) return 0;
  return pgm_read_dword(&(BuiltInPalettes[idx][c]));
}
