
void client_state() {
  bool anyNew = false;

  for (uint8_t i = 0; i < CL_COUNT; i++) {
    ClientTrack& c = clients[i];
    if (c.ip[0] == '\0') continue;
    if (strcmp(c.ip, c.last) == 0) continue;

    copy_cstr(c.last, sizeof(c.last), c.ip);
    anyNew = true;

    DEBUG_PRINTF_P("client %s: %s\n", CLIENT_SLOT_NAME[i], c.ip);
  }

  if (client_loged_out != client_loged_out_last) {
    client_loged_out_last = client_loged_out;
    anyNew = true;
  }

  if (!anyNew) return;

  #ifdef ENABLE_webSockets
    publish_WS("client changed");
  #endif
  #ifdef ENABLE_MQTT
    if (MQTT_connected) publish_Mqtt(mqtt_event, "client changed");
  #endif
}
