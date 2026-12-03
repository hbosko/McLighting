//TODO: choose default if not wifi connect--- webpage or AP_mode?
#if include_indexHTML == 1
  #include "index_HTML.h"
#endif
#include "notFound_HTML.h"
#include "brd_settings_HTML.h"

// Adds the no-cache headers the pages need (3 lines instead of 9 per handler).
static inline void no_cache(AsyncWebServerResponse* response) {
  response->addHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
  response->addHeader(F("Pragma"), F("no-cache"));
  response->addHeader(F("Expires"), F("-1"));
}

static inline void send_gz_page(AsyncWebServerRequest* request, const uint8_t* data, size_t len) {
  AsyncWebServerResponse* response = request->beginResponse_P(200, F("text/html"), data, len);
  response->addHeader(F("Content-Encoding"), F("gzip"));
  no_cache(response);
  request->send(response);
}

void custom_webserver_path(){
  #ifdef ENABLE_UDP
    serverOn_UDP();
  #endif

  server.on(serverURL_getModes, HTTP_GET, [](AsyncWebServerRequest * request) {
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    //palette_json(*response); //FASTLED
    listModesJSON(*response); //ws2812
    request->send(response);
  });
    
    //save strip settings
  server.on(serverURL_strip_state, HTTP_POST, handle_strip_state);

  server.on(serverURL_edit_palettes, HTTP_GET, [](AsyncWebServerRequest* request) {
    //remember_client(Settings_client, request);
    send_gz_page(request, palette_editor_html_gz, palette_editor_html_gz_len);
  });

    server_builtin_palettes();
    handler_save_palettes();

  /* // websockets faster, this stable... someday... 
  // TODO: if AP mode, dont use WS... will fill buffer.

    server.on("/set_brightness", HTTP_GET, [](AsyncWebServerRequest * request) {
      if (request->hasParam("v")) {
        int val = request->getParam("v")->value().toInt();
        
        if (val >= 0 && val <= 255) {
          brightness = val;
          
          if (strip) {
            strip->setBrightness(brightness);
            strip->trigger();
          }

            save_strip_state_ticker.detach();
            save_strip_state_ticker.once(save_ticker_state_time, Trigger_Save_State);
        }
      }

      request->send(200, "application/json", "{\"status\":\"success\"}");
    });

    server.on("/get_brightness", HTTP_GET, [](AsyncWebServerRequest * request) {
      char buf[4];
      snprintf(buf, sizeof(buf), "%d", (int)(brightness / 2.55));
      request->send(200, "text/plain", buf);
      
          save_strip_state_ticker.detach();
          save_strip_state_ticker.once(save_ticker_state_time, Trigger_Save_State);

      #ifdef DEBUG
        DEBUG_PRINTLN("/get_brightness: ");
        DEBUG_PRINTLN(buf);
      #endif
    });

    server.on("/set_speed", HTTP_POST, [](AsyncWebServerRequest * request) {
      if (request->hasParam("d", true)) {
        int speedVal = request->getParam("d", true)->value().toInt();
        ws2812fx_speed = constrain(speedVal, 0, 255);
        
        if (strip) {
          strip->setSpeed(convertSpeed(ws2812fx_speed));
          strip->trigger();
        }

        #ifdef DEBUG
          DEBUG_PRINT("ws2812fx_speed set to: ");
          DEBUG_PRINTLN(ws2812fx_speed);
        #endif

          save_strip_state_ticker.detach();
          save_strip_state_ticker.once(save_ticker_state_time, Trigger_Save_State);
      }
      request->send(200, "text/plain", "OK");
    });

    server.on("/get_speed", HTTP_GET, [](AsyncWebServerRequest * request) {
      char buf[4];
      snprintf(buf, sizeof(buf), "%d", ws2812fx_speed);
      request->send(200, "text/plain", buf);
      
      #ifdef DEBUG
        DEBUG_PRINTLN("/get_speed: ");
        DEBUG_PRINTLN(buf);
      #endif
    });

    server.on("/get_switch", HTTP_GET, [](AsyncWebServerRequest * request) {
      request->send(200, "text/plain", (Mode == OFF) ? "0" : "1");
    });

    server.on("/get_color", HTTP_GET, [](AsyncWebServerRequest * request) {
      char rgbcolor[8]; 
      snprintf(rgbcolor, sizeof(rgbcolor), "%02X%02X%02X", main_color.red, main_color.green, main_color.blue);
      request->send(200, "text/plain", rgbcolor);
      
          save_strip_state_ticker.detach();
          save_strip_state_ticker.once(save_ticker_state_time, Trigger_Save_State);
      #ifdef DEBUG
        DEBUG_PRINTLN("/get_color: ");
        DEBUG_PRINTLN(rgbcolor);
      #endif
    });
  */

}

static void send_index_page(AsyncWebServerRequest* request) {
  const bool has_html = LittleFS.exists(F("/index.html"));
  const bool has_gz   = !has_html && LittleFS.exists(F("/index.html.gz"));

  if (has_html) {
    AsyncWebServerResponse* response = request->beginResponse(LittleFS, "/index.html", F("text/html"));
    no_cache(response);
    request->send(response);
    return;
  }
  if (has_gz) {
    AsyncWebServerResponse* response = request->beginResponse(LittleFS, "/index.html.gz", F("text/html"));
    response->addHeader(F("Content-Encoding"), F("gzip"));
    no_cache(response);
    request->send(response);
    return;
  }

  AsyncResponseStream* response = request->beginResponseStream(F("text/html"));
  no_cache(response);
  Send_AP_html(response); // WIFIMANAGER or
  request->send(response);
}

void init_WEB_server() {
  HTTP_enabled = 1;

  server.on(wifiPath, HTTP_ANY, [](AsyncWebServerRequest* request) { request->send(404); });
  server.on(esp_settings_path, HTTP_ANY, [](AsyncWebServerRequest* request) { request->send(404); });


  #if include_indexHTML == 1

    server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
      remember_client(HTTP_client, request);
      send_gz_page(request, index_html_gz, index_html_gz_len); //MAIN index page
    });

  #else
    server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
      remember_client(HTTP_client, request);

      if (apActive) {
        AsyncResponseStream* response = request->beginResponseStream(F("text/html"));
        no_cache(response);
        Send_AP_html(response);
        request->send(response);
        return;
      }
      send_index_page(request);
    });
  #endif

  server.on(serverURL_ESP_info, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    no_cache(response);
    ESPinfo(*response);
    request->send(response);
  });

  // board settings
  server.on(serverURL_BRD_sett_json, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    brd_json(*response);
    request->send(response);
  });

  server.on(serverURL_BRD_sett_save, HTTP_ANY, handle_esp_settings_save);

  server.on(serverURL_BRD_sett_html, HTTP_GET, [](AsyncWebServerRequest* request) {
    remember_client(Settings_client, request);
    send_gz_page(request, brd_settings_html_gz, brd_settings_html_gz_len);
  });

  // scanners
  server.on(serverURL_scan_wifi, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    scanWifi(*response);
    request->send(response);
  });

  server.on(serverURL_scan_i2c, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    scan_i2c(*response);
    request->send(response);
  });

  custom_webserver_path();

  server.serveStatic("/", LittleFS, "/");

  server.onNotFound([](AsyncWebServerRequest* request) {
    remember_client(NotFound_client, request);

    if (apActive) {
      AsyncWebServerResponse* r = request->beginResponse(302, F("text/plain"), F(""));
      r->addHeader(F("Location"), localIPURL);
      r->addHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
      r->addHeader(F("Connection"), F("close"));
      request->send(r);
      return;
    }

    AsyncWebServerResponse* response = request->beginResponse_P(404, F("text/html"), notFound_html_gz, notFound_html_gz_len);
    response->addHeader(F("Content-Encoding"), F("gzip"));
    no_cache(response);
    request->send(response);

    DEBUG_PRINTF_P("404 [%s] %s%s\n", NotFound_client, request->host().c_str(), request->url().c_str());
  });

  server.begin();
  DEBUG_PRINTLN(F("WEB server started."));
}


void WIFIMANAGER_server_path() {

  initAP_path();

  server.on(serverURL_edit_ap, HTTP_ANY, [](AsyncWebServerRequest* request) {
    remember_client(wifi_edit_client, request);

    AsyncResponseStream* response = request->beginResponseStream(F("text/html"));
    no_cache(response);
    Send_AP_html(response);
    request->send(response);
    DEBUG_PRINTLN(F("Served AP edit page"));
  });

  server.on(serverURL_ESP_cmd, HTTP_POST, handle_wm_cmd);
  server.on(serverURL_wifi_save, HTTP_POST, handle_wifisave);
}