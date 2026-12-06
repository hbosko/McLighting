
void publish_WS(const char* msg) {
  #ifdef ENABLE_webSockets
    if (msg == nullptr) return;

    if (ws.count() == 0) return;

    char frame[72 + JSON_SCRATCH_SIZE];
    const int n = snprintf(frame, sizeof(frame), "%s", msg);
    if (n <= 0) return;
    ws.textAll(frame, (n < (int)sizeof(frame)) ? (size_t)n : sizeof(frame) - 1);
  #else
    (void)msg;
  #endif
}

void ws_publish_info() {
  #ifdef ENABLE_webSockets
    if (ws.count() == 0) return;

    char buf[JSON_SCRATCH_SIZE];
    const size_t n = ESPinfo_json(buf, sizeof(buf));
    if (n == 0) return;
    publish_WS(buf);
  #endif
}
