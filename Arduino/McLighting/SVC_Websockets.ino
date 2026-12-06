
#ifdef ENABLE_webSockets

constexpr size_t WS_PAYLOAD_MAX = 128;

void init_webSockets() {
  ws.onEvent(wsEvent);
  server.addHandler(&ws);
  DEBUG_PRINTF_P("WebSocket on %s\n", ws_path);
}

void wsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client, AwsEventType type,
             void* arg, uint8_t* data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT: {
      char ipbuf[16];
      ip_to_cstr(client->remoteIP(), ipbuf, sizeof(ipbuf));
      DEBUG_PRINTF_P("WS[%u] connect %s\n", client->id(), ipbuf);

      send_strip_state_ws(client);
        ws_publish_info();

      break;
    }

    case WS_EVT_DISCONNECT:
      DEBUG_PRINTF_P("WS[%u] disconnect\n", client->id());
      break;

    case WS_EVT_ERROR:
      DEBUG_PRINTF_P("WS[%u] error %u\n", client->id(), arg ? *(uint16_t*)arg : 0);
      break;

    case WS_EVT_PONG:
      break;

    case WS_EVT_DATA: {
      AwsFrameInfo* info = (AwsFrameInfo*)arg;
      if (info == nullptr || !info->final || info->index != 0) break;
      if (info->opcode != WS_TEXT) break;
      if (len == 0) break;

      static char payload[WS_PAYLOAD_MAX];
      const size_t n = (len < sizeof(payload) - 1) ? len : sizeof(payload) - 1;
      memcpy(payload, data, n);
      payload[n] = '\0';

      if (len >= sizeof(payload)) {
        DEBUG_PRINTF_P("WS[%u] frame truncated from %u to %u\n", client->id(), (unsigned)len, (unsigned)n);
      }

      {
        const IPAddress ip = client->remoteIP();
        snprintf(WS_client, CLIENT_IP_LEN, "%u.%u.%u.%u", (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);
      }

      if (handle_strip_payload(payload, n)) {
        send_strip_state_ws(client);
      }
      CheckPayload(payload, n);
      break;
    }
  }
}

#endif  