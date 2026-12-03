
void client_state() {
  if (client_loged_out != client_loged_out_last) {
    client_loged_out_last = client_loged_out;
    notifyClients(notify_evt, "clients logged out");
    DEBUG_PRINTF_P("client_loged_out: %u\n", client_loged_out);
  }

  if (manual_reboot_req != manual_reboot_req_last) {
    manual_reboot_req_last = manual_reboot_req;
    notifyClients(notify_evt, "manual_reboot");
    DEBUG_PRINTF_P("manual_reboot_req: %u\n", manual_reboot_req);
  }

  for (uint8_t i = 0; i < CL_COUNT; i++) {
    ClientTrack& c = clients[i];
    if (strcmp(c.ip, c.last) == 0) continue;
    copy_cstr(c.last, CLIENT_IP_LEN, c.ip);

    char buf[40];
    snprintf(buf, sizeof(buf), "%s: %s", CLIENT_SLOT_NAME[i], c.ip);
    notifyClients(notify_evt, buf);
    DEBUG_PRINTLN(buf);
  }
}
