
const uint8_t gGradientPaletteCount = 3;

const char* const gGradientPaletteNames[] PROGMEM = {
  "Sunset Real", "Rivendell", "Ocean Breeze", "Red & Blue", "Yellowout", 
  "Analogous", "Splash", "Pastel", "Sunset 2", "Beech", "Vintage", 
  "Departure", "Landscape", "Beach", "Sherbet", "Hult", "Hult 64", 
  "Drywet", "Jul", "Grintage", "Rewhi", "Tertiary", "Fire", "Icefire", 
  "Cyane", "Light Pink", "Autumn", "Magenta", "Magred", "Yelmag", 
  "Yelblu", "Orange & Teal", "Tiamat", "April Night", "Orangery", "C9", 
  "Sakura", "Aurora", "Atlantica", "C9 2", "C9 New", "Temperature", 
  "Aurora 2", "Retro Clown", "Candy", "Toxy Reaf", "Fairy Reaf", 
  "Semi Blue", "Pink Candy", "Red Reaf", "Aqua Flash", "Yelblu Hot", 
  "Lite Light", "Red Flash", "Blink Red", "Red Shift", "Red Tide", "Candy 2"
};


void palette_json(Print& output) {
  output.print(F("{\"type\":\"palettes\",\"src\":\"g\",\"list\":["));

  for (uint8_t i = 0; i < gGradientPaletteCount; i++) {
    if (i) output.print(',');
    output.print(F("{\"id\":"));
    output.print(i);
    output.print(F(",\"nm\":\""));
    const char* nm = (const char*)pgm_read_ptr(&(gGradientPaletteNames[i]));
    for (const char* q = nm; *q; q++) {
      if (*q == '"' || *q == '\\') output.print('\\');
      output.print(*q);
    }
    output.print(F("\"}"));
  }
  output.print(F("]}"));
}
