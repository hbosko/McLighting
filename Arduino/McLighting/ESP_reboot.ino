unsigned long RBT_previousMillis = 0;
unsigned long RBT_startTime      = 0;
unsigned long RBT_elapsedTime    = 0;
bool          RBT_enabled        = false;

void esp_reboot_timer() {
  const unsigned long now = millis();

  if (esp_reboot && !RBT_enabled) {
    RBT_startTime       = now;
    RBT_previousMillis  = now;
    RBT_enabled         = true;
    esp_reboot          = false;
    DEBUG_PRINTLN(F("Reboot scheduled in 5 s"));
    notifyClients(notify_evt, "Reboot in 5 sec..");
  }

  if (!RBT_enabled) return;
  if (now - RBT_startTime < FIVE_SECOND) return;

  RBT_enabled     = false;
  RBT_elapsedTime = now - RBT_startTime;
  DEBUG_PRINTF_P("Rebooting after %lu ms\n", RBT_elapsedTime);
  notifyClients(notify_evt, "ESP rebooting NOW..");

  delay(100);
  ESP_REBOOT;
}
