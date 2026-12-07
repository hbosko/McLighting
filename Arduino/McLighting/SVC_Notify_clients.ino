
void publish_WS(const char* msg) {
  #ifdef ENABLE_webSockets
    if (msg == nullptr || ws.count() == 0) return;
    ws.textAll(msg, strlen(msg));
  #else
    (void)msg;
  #endif
}

void ws_info_loop() {
  #ifdef ENABLE_webSockets
    if (!ws_info_req) return;
    ws_info_req = false;
    if (apActive || ws.count() == 0) return;
    const size_t n = ESPinfo_json(json_scratch, sizeof(json_scratch));
    if (n > 0) ws.textAll(json_scratch, n);
  #endif
}
