
extern const char HEX_DIGIT[];
const char HEX_DIGIT[] = "0123456789ABCDEF";

void palettes_builtin_json(Print& output) {
  output.print(F("{\"type\":\"palettes\",\"src\":\"b\",\"list\":["));

  for (uint8_t i = 0; i < BUILTIN_PALETTE_COUNT; i++) {
    if (i) output.print(',');

    output.print(F("{\"id\":"));
    output.print(i);

    char nameBuffer[32];
    nameBuffer[0] = '\0';
    strncpy_P(nameBuffer, (const char*)pgm_read_ptr(&(BuiltInPalettesNames[i])), sizeof(nameBuffer) - 1);
    nameBuffer[sizeof(nameBuffer) - 1] = '\0';

    output.print(F(",\"nm\":\""));
    for (const char* q = nameBuffer; *q; q++) {
      if (*q == '"' || *q == '\\') output.print('\\');
      output.print(*q);
    }
    output.print('"');

    output.print(F(",\"clr\":["));
    for (uint8_t c = 0; c < 3; c++) {
      if (c) output.print(',');
      output.print('"');
      output.print(F("#"));
      const uint32_t color = pgm_read_dword(&(BuiltInPalettes[i][c])) & 0xFFFFFF;
      for (int8_t shift = 20; shift >= 0; shift -= 4) {
        output.print((char)pgm_read_byte(&HEX_DIGIT[(color >> shift) & 0x0F]));
      }
      output.print('"');
    }
    output.print(F("]}"));
  }
  output.print(F("]}"));
}
