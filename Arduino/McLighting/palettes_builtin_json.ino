
void palettes_builtin_json(Print& output) {
  JsonOut j(output);
  j.obj();
  j.s(F("type"), "palettes");
  j.s(F("src"),  "b");
  j.arr(F("list"));
  for (uint8_t i = 0; i < BUILTIN_PALETTE_COUNT; i++) {
    char name[PALETTE_NAME_LEN];
    builtin_palette_name(i, name, sizeof(name));

    j.obj();
    j.u(F("id"), i);
    j.s(F("nm"), name);
    j.arr(F("clr"));
    for (uint8_t c = 0; c < 3; c++) {
      char hex[8];
      write_hex_color(hex, builtin_palette_color(i, c));
      j.s(nullptr, hex);
    }
    j.end();
    j.end();
  }
  j.end();
  j.end();
}

void server_builtin_palettes() {
  server.on(serverURL_get_builtin_palettes, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    palettes_builtin_json(*response);
    request->send(response);
  });
}
