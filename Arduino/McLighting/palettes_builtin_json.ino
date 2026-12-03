void server_builtin_palettes(){
  server.on(serverURL_get_builtin_palettes, HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    palettes_builtin_json(*response);
    request->send(response);
  });
}

static void addPaletteColor(JsonArray colorsArray, uint32_t color) {
  char hexBuffer[9];
  sprintf(hexBuffer, "#%06lX", (unsigned long)(color & 0xFFFFFF));
  colorsArray.add(hexBuffer);
}

void palettes_builtin_json(Print& output) {
  output.print(F("{\"type\":\"palettes\",\"src\":\"b\",\"list\":["));

  bool first = true;

  for (uint8_t i = 0; i < BUILTIN_PALETTE_COUNT; i++) {
    if (!first) {
      output.print(',');
    }
    first = false;

    JsonDocument doc;
    doc[F("id")] = i;

    char nameBuffer[32];
    nameBuffer[0] = '\0';
    strncpy_P(nameBuffer, (const char*)pgm_read_ptr(&(BuiltInPalettesNames[i])), sizeof(nameBuffer) - 1);
    doc[F("nm")] = nameBuffer;

    JsonArray colorsArray = doc[F("clr")].to<JsonArray>();
    for (uint8_t c = 0; c < 3; c++) {
      addPaletteColor(colorsArray, pgm_read_dword(&(BuiltInPalettes[i][c])));
    }
    serializeJson(doc, output);
  }
  output.print(F("]}"));
}