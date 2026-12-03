
#define palette_custom_path "/palette.json"

void save_palette_custom_json() {
  JsonDocument doc;
  
  doc[F("type")] = "palettes";
  JsonArray list = doc["list"].to<JsonArray>();

  for (uint8_t i = 0; i < actual_custom_palette_count; i++) {
    JsonObject paletteObj = list.add<JsonObject>();
    paletteObj[F("id")] = i;
    paletteObj[F("name")] = myCustomPaletteNames[i];

    JsonArray colorsArray = paletteObj["colors"].to<JsonArray>();
    for (uint8_t c = 0; c < 3; c++) {
      char hexBuffer[9]; 
      sprintf(hexBuffer, "#%06X", myCustomPalettes[i][c]);
      colorsArray.add(hexBuffer);
    }
  }

  File configFile = LittleFS.open(palette_custom_path, "w");
  if (configFile) {
      DEBUG_PRINTLN("Saving palettes ...");
    serializeJson(doc, configFile);
    configFile.close();
  }
}

void load_palette_custom_json() {
  File configFile = LittleFS.open(palette_custom_path, "r");
  if (!configFile) {
    actual_custom_palette_count = 0;
    return;
  }

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, configFile);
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
    
    const char* name = palette["name"] | "unknown palette";
    strncpy(myCustomPaletteNames[idx], name, sizeof(myCustomPaletteNames[idx]) - 1);
    myCustomPaletteNames[idx][sizeof(myCustomPaletteNames[idx]) - 1] = '\0';

    JsonArray colors = palette["colors"].as<JsonArray>();
    for (uint8_t c = 0; c < 3 && c < colors.size(); c++) {
      const char* hexColor = colors[c];
      if (hexColor && hexColor[0] == '#') {
        myCustomPalettes[idx][c] = strtoul(hexColor + 1, NULL, 16);
      } else {
        myCustomPalettes[idx][c] = 0x000000;
      }
    }
    actual_custom_palette_count++;
  }

    DEBUG_PRINT("Load palettes from FS: ");
    DEBUG_PRINTLN(actual_custom_palette_count);
}

void init_palette_custom_json(){
  if (!LittleFS.exists(palette_custom_path)){
      DEBUG_PRINTLN("Palette.json not found, generating new...");
    actual_custom_palette_count = 0;
    save_palette_custom_json();
  } else {
    load_palette_custom_json();
  }
}

void handler_save_palettes() {
  server.on(serverURL_save_palettes, HTTP_POST, 
    [](AsyncWebServerRequest *request) {
      if (request->_tempObject == nullptr) {
        request->send(400, "application/json", F("{\"status\":\"error\",\"message\":\"No data received\"}"));
        return;
      }
      
      JsonDocument doc;
      String* body = (String*)(request->_tempObject);
      DeserializationError error = deserializeJson(doc, *body);
      
      delete body;
      request->_tempObject = nullptr;

      if (error) {
        request->send(400, "application/json", F("{\"status\":\"error\",\"message\":\"Wrong data format\"}"));
        return;
      }

      if (doc["type"] != "palettes" || !doc["list"].is<JsonArray>()) {
        DEBUG_PRINTLN("not good JSON structure!");
        request->send(422, "application/json", F("{\"status\":\"error\",\"message\":\"Denied: Wrong palette structure!\"}"));
        return;
      }

      File configFile = LittleFS.open(palette_custom_path, "w");
      if (!configFile) {
        request->send(500, "application/json", F("{\"status\":\"error\",\"message\":\"LittleFS err open file palette.json\"}"));
        return;
      }

      doc.shrinkToFit();
      serializeJson(doc, configFile);
      configFile.close();

      load_palette_custom_json(); 
      DEBUG_PRINTLN("Palette.json read OK!");

      request->send(200, "application/json", F("{\"status\":\"success\",\"message\":\"Palete success saved!\"}"));
    },
    
    [](AsyncWebServerRequest *request, const String& filename, size_t index, uint8_t *data, size_t len, bool final) {},
    
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
      if (total > 4000) return; 

      if (index == 0) {
        request->_tempObject = new String();
      }

      if (request->_tempObject != nullptr) {
        String* body = (String*)(request->_tempObject);
        body->concat((char*)data, len);
      }
    }
  );
}

