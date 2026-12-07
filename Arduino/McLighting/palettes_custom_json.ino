
constexpr size_t PALETTE_POST_MAX = 4000;

static void palettes_custom_write(Print& out) {
  JsonOut j(out);
  j.obj();
  j.s(F("type"), "palettes");
  j.arr(F("list"));
  for (uint8_t i = 0; i < actual_custom_palette_count; i++) {
    j.obj();
    j.u(F("id"), i);
    j.s(F("name"), myCustomPaletteNames[i]);
    j.arr(F("colors"));
    for (uint8_t c = 0; c < 3; c++) {
      char hex[8];
      write_hex_color(hex, myCustomPalettes[i][c]);
      j.s(nullptr, hex);
    }
    j.end();   // colors
    j.end();   // palette
  }
  j.end();     // list
  j.end();     // root
}

bool save_palette_custom_json() {
  const bool ok = fs_write_atomic(palette_custom_path, palettes_custom_write);
  DEBUG_PRINTLN(ok ? F("palette.json saved") : F("palette.json write failed, old file kept"));
  return ok;
}

static uint8_t palettes_from_json(JsonDocument& doc) {
  uint8_t n = 0;
  for (JsonObject palette : doc[F("list")].as<JsonArray>()) {
    if (n >= MAX_CUSTOM_PALETTES) break;

    const char* name = palette[F("name")] | "palette";
    copy_cstr(myCustomPaletteNames[n], PALETTE_NAME_LEN, name);

    JsonArray colors = palette[F("colors")].as<JsonArray>();
    for (uint8_t c = 0; c < 3; c++) {
      const char* hex = (c < colors.size()) ? colors[c].as<const char*>() : nullptr;
      myCustomPalettes[n][c] = (hex != nullptr && hex[0] == '#')
                                 ? (uint32_t)(strtoul(hex + 1, nullptr, 16) & 0xFFFFFF)
                                 : 0;
    }
    n++;
  }
  return n;
}

void load_palette_custom_json() {
  actual_custom_palette_count = 0;

  File f = LittleFS.open(palette_custom_path, "r");
  if (!f) return;

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    DEBUG_PRINTF_P("palette.json parse error: %s\n", err.c_str());
    return;
  }
  actual_custom_palette_count = palettes_from_json(doc);
  DEBUG_PRINTF_P("custom palettes loaded: %u\n", (unsigned)actual_custom_palette_count);
}

void init_palette_custom_json() {
  if (!LittleFS.exists(palette_custom_path)) {
    actual_custom_palette_count = 0;
    save_palette_custom_json();
  } else {
    load_palette_custom_json();
  }
}

void handler_save_palettes() {
  server.on(serverURL_save_palettes, HTTP_POST,
    [](AsyncWebServerRequest* request) {
      char* body = (char*)request->_tempObject;
      if (body == nullptr) {
        request->send(400, F("application/json"), F("{\"status\":\"error\",\"message\":\"No data received\"}"));
        return;
      }

      JsonDocument doc;
      const DeserializationError error = deserializeJson(doc, body);
      free(body);
      request->_tempObject = nullptr;

      if (error) {
        request->send(400, F("application/json"), F("{\"status\":\"error\",\"message\":\"Wrong data format\"}"));
        return;
      }
      if (!(doc[F("type")] == "palettes") || !doc[F("list")].is<JsonArray>()) {
        request->send(422, F("application/json"), F("{\"status\":\"error\",\"message\":\"Denied: Wrong palette structure!\"}"));
        return;
      }

      actual_custom_palette_count = palettes_from_json(doc);
      doc.clear();

      if (!save_palette_custom_json()) {
        request->send(500, F("application/json"), F("{\"status\":\"error\",\"message\":\"LittleFS error writing palette.json\"}"));
        return;
      }
      if (paletteIsCustom && isCustomPaletteActive) strip_req_color = true;   // re-apply edited colours

      request->send(200, F("application/json"), F("{\"status\":\"success\",\"message\":\"Palette saved\"}"));
    },
    nullptr,
    [](AsyncWebServerRequest* request, uint8_t* data, size_t len, size_t index, size_t total) {
      if (total == 0 || total > PALETTE_POST_MAX) return;     // too big: _tempObject stays null -> 400
      if (index == 0) {
        if (request->_tempObject != nullptr) return;
        request->_tempObject = malloc(total + 1);
        if (request->_tempObject == nullptr) return;
      }
      char* body = (char*)request->_tempObject;
      if (body == nullptr || index + len > total) return;
      memcpy(body + index, data, len);
      if (index + len == total) body[total] = '\0';
    }
  );
}
