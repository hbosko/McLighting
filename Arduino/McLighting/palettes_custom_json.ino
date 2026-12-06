
#define palette_custom_path     "/palette.json"
#define palette_custom_tmp_path "/palette.tmp"

// 20 palettes x 3 colours as "#RRGGBB" plus names is ~2 KB; 4 KB is plenty and
// keeps the upload buffer out of the way of the rest of the heap.
constexpr size_t PALETTE_BODY_MAX = 4096;

void save_palette_custom_json() {
  File f = LittleFS.open(palette_custom_tmp_path, "w");
  if (!f) {
    DEBUG_PRINTLN(F("palette.tmp open failed"));
    return;
  }

  f.print(F("{\"type\":\"palettes\",\"list\":["));
  for (uint8_t i = 0; i < actual_custom_palette_count; i++) {
    if (i) f.print(',');
    f.print(F("{\"id\":"));
    f.print(i);
    f.print(F(",\"name\":\""));
    for (const char* q = myCustomPaletteNames[i]; *q; q++) {
      if (*q == '"' || *q == '\\') f.print('\\');
      if ((uint8_t)*q < 0x20) continue;
      f.print(*q);
    }
    f.print(F("\",\"colors\":["));
    for (uint8_t c = 0; c < 3; c++) {
      char hexBuffer[10];
      snprintf(hexBuffer, sizeof(hexBuffer), "\"#%06lX\"", (unsigned long)(myCustomPalettes[i][c] & 0xFFFFFF));
      if (c) f.print(',');
      f.print(hexBuffer);
    }
    f.print(F("]}"));
  }
  const size_t written = f.print(F("]}"));
  f.close();

  if (written == 0 || !fs_commit(palette_custom_tmp_path, palette_custom_path)) {
    DEBUG_PRINTLN(F("palette.json write failed, old file kept"));
    LittleFS.remove(palette_custom_tmp_path);
  }
}

void load_palette_custom_json() {
  File configFile = LittleFS.open(palette_custom_path, "r");
  if (!configFile) {
    actual_custom_palette_count = 0;
    return;
  }


  JsonDocument filter;
  filter[F("list")][0][F("name")]   = true;
  filter[F("list")][0][F("nm")]     = true;
  filter[F("list")][0][F("colors")] = true;
  filter[F("list")][0][F("clr")]    = true;

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, configFile, DeserializationOption::Filter(filter));
  configFile.close();

  if (error) {
      DEBUG_PRINTLN("error read palettes JSON!");
    actual_custom_palette_count = 0;
    return;
  }

  JsonArray list = doc["list"].as<JsonArray>();
  actual_custom_palette_count = 0;

  for (JsonObject palette : list) {
    if (actual_custom_palette_count >= MAX_CUSTOM_PALETTES) break;

    uint8_t idx = actual_custom_palette_count;
    
    const char* name = palette["name"] | (palette["nm"] | "unknown palette");
    strncpy(myCustomPaletteNames[idx], name, sizeof(myCustomPaletteNames[idx]) - 1);
    myCustomPaletteNames[idx][sizeof(myCustomPaletteNames[idx]) - 1] = '\0';

    JsonArrayConst colors = palette["colors"].is<JsonArrayConst>()
                          ? palette["colors"].as<JsonArrayConst>()
                          : palette["clr"].as<JsonArrayConst>();
    // Unset slots are black, not whatever the previous palette left there.
    for (uint8_t c = 0; c < 3; c++) {
      const char* hexColor = (c < colors.size()) ? (const char*)colors[c] : nullptr;
      myCustomPalettes[idx][c] = (hexColor && hexColor[0] == '#')
                               ? (strtoul(hexColor + 1, NULL, 16) & 0xFFFFFF)
                               : 0x000000;
    }
    actual_custom_palette_count++;
  }

    DEBUG_PRINT("Load palettes from FS: ");
    DEBUG_PRINTLN(actual_custom_palette_count);
}

void init_palette_custom_json(){
  fs_recover(palette_custom_tmp_path, palette_custom_path);
  if (!LittleFS.exists(palette_custom_path)){
      DEBUG_PRINTLN("Palette.json not found, generating new...");
    actual_custom_palette_count = 0;
    save_palette_custom_json();
  } else {
    load_palette_custom_json();
  }
}

void save_palettes_request(AsyncWebServerRequest *request) {

  struct Body { size_t len; size_t cap; char data[1]; };
  Body* body = (Body*)request->_tempObject;
  request->_tempObject = nullptr;

  if (body == nullptr || body->len == 0) {
    free(body);
    request->send(413, "application/json", F("{\"status\":\"error\",\"message\":\"No data received (or larger than 4 KB)\"}"));
    return;
  }
  body->data[body->len] = '\0';

  {
    JsonDocument filter;
    filter[F("type")] = true;
    filter[F("list")][0][F("name")]   = true;
    filter[F("list")][0][F("colors")] = true;

    JsonDocument doc;
    const DeserializationError error =
        deserializeJson(doc, (const char*)body->data, body->len, DeserializationOption::Filter(filter));
    if (error) {
      free(body);
      request->send(400, "application/json", F("{\"status\":\"error\",\"message\":\"Wrong data format\"}"));
      return;
    }
    if (doc["type"] != "palettes" || !doc["list"].is<JsonArrayConst>()) {
      free(body);
      DEBUG_PRINTLN("not good JSON structure!");
      request->send(422, "application/json", F("{\"status\":\"error\",\"message\":\"Denied: Wrong palette structure!\"}"));
      return;
    }
  }

  File configFile = LittleFS.open(palette_custom_tmp_path, "w");
  if (!configFile) {
    free(body);
    request->send(500, "application/json", F("{\"status\":\"error\",\"message\":\"LittleFS err open file palette.json\"}"));
    return;
  }
  const size_t written = configFile.write((const uint8_t*)body->data, body->len);
  const size_t expected = body->len;
  configFile.close();
  free(body);

  if (written != expected || !fs_commit(palette_custom_tmp_path, palette_custom_path)) {
    LittleFS.remove(palette_custom_tmp_path);
    DEBUG_PRINTLN(F("palette.json write failed, old file kept"));
    request->send(500, "application/json", F("{\"status\":\"error\",\"message\":\"LittleFS write failed, old palettes kept\"}"));
    return;
  }

  load_palette_custom_json();
  DEBUG_PRINTLN("Palette.json read OK!");

  if (isCustomPaletteActive) {
    if (paletteIdx >= actual_custom_palette_count) {
      isCustomPaletteActive = false;
      Trigger_Save_State();
    }
    Mode = SETCOLOR;
  }

  request->send(200, "application/json", F("{\"status\":\"success\",\"message\":\"Palete success saved!\"}"));
}

void collect_palettes_body(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
  struct Body { size_t len; size_t cap; char data[1]; };

  if (total == 0 || total > PALETTE_BODY_MAX) return;

  if (index == 0) {
    if (request->_tempObject != nullptr) { free(request->_tempObject); request->_tempObject = nullptr; }

    const size_t need = sizeof(Body) + total;
    #if defined(ESP8266)
      if (ESP.getMaxFreeBlockSize() < need + 2048) return;
    #else
      if (ESP.getMaxAllocHeap() < need + 4096) return;
    #endif

    Body* b = (Body*)malloc(need);
    if (b == nullptr) return;
    b->len = 0;
    b->cap = total;
    request->_tempObject = b;
  }

  Body* b = (Body*)request->_tempObject;
  if (b == nullptr) return;
  if (index != b->len || b->len + len > b->cap) {
    free(b);
    request->_tempObject = nullptr;
    return;
  }
  memcpy(b->data + b->len, data, len);
  b->len += len;
}

extern const char HEX_DIGIT[];
void palettes_custom_json(Print& output) {
  output.print(F("{\"type\":\"palettes\",\"src\":\"c\",\"list\":["));

  for (uint8_t i = 0; i < actual_custom_palette_count; i++) {
    if (i) output.print(',');

    output.print(F("{\"id\":"));
    output.print(i);

    output.print(F(",\"nm\":\""));
    for (const char* q = myCustomPaletteNames[i]; *q; q++) {
      if (*q == '"' || *q == '\\') output.print('\\');
      if ((uint8_t)*q < 0x20) continue;
      output.print(*q);
    }
    output.print('"');

    output.print(F(",\"clr\":["));
    for (uint8_t c = 0; c < 3; c++) {
      if (c) output.print(',');
      output.print(F("\"#"));
      const uint32_t color = myCustomPalettes[i][c] & 0xFFFFFF;
      for (int8_t shift = 20; shift >= 0; shift -= 4) {
        output.print((char)pgm_read_byte(&HEX_DIGIT[(color >> shift) & 0x0F]));
      }
      output.print('"');
    }
    output.print(F("]}"));
  }
  output.print(F("]}"));
}
