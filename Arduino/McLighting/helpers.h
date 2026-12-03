#pragma once

bool esp_reboot = false; 

char clean_board_name[32] = "";

// Runtime-safe string copy: always NUL terminated, never overruns.
static inline void copy_cstr(char* dst, size_t dst_len, const char* src) {
  if (dst == nullptr || dst_len == 0) return;
  if (src == nullptr) { dst[0] = '\0'; return; }
  strncpy(dst, src, dst_len - 1);
  dst[dst_len - 1] = '\0';
}

static inline bool is_value_param(const AsyncWebParameter* p) {
  return p != nullptr && !p->isFile();
}

static inline void html_escape(const char* in, char* out, size_t out_len) {
  if (out == nullptr || out_len == 0) return;
  size_t o = 0;
  for (const char* p = in; p != nullptr && *p != '\0' && o + 7 < out_len; p++) {
    const char* rep = nullptr;
    switch (*p) {
      case '&':  rep = "&amp;";  break;
      case '<':  rep = "&lt;";   break;
      case '>':  rep = "&gt;";   break;
      case '"':  rep = "&quot;"; break;
      case '\'': rep = "&#39;";  break;
      default: break;
    }
    if (rep != nullptr) { const size_t n = strlen(rep); memcpy(out + o, rep, n); o += n; }
    else                { out[o++] = *p; }
  }
  out[o] = '\0';
}

#if defined(ESP32)
const char* getResetReason_esp32() {
  switch (esp_reset_reason()) {
    case ESP_RST_UNKNOWN:   return "Unknown";
    case ESP_RST_POWERON:   return "Power_on";
    case ESP_RST_EXT:       return "External";
    case ESP_RST_SW:        return "esp_restart()";
    case ESP_RST_PANIC:     return "Crash/Panic";
    case ESP_RST_INT_WDT:   return "Interrupt Watchdog";
    case ESP_RST_TASK_WDT:  return "Task Watchdog";
    case ESP_RST_WDT:       return "RST_WDT";
    case ESP_RST_DEEPSLEEP: return "Deep Sleep";
    case ESP_RST_BROWNOUT:  return "Brownout reset";
    case ESP_RST_SDIO:      return "Reset SDIO";
    default:                return "Undefined";
  }
}
#endif

// RSSI
int8_t getRSSIasQuality(int8_t rssi) {
  int q = 2 * ((int)rssi + 100);
  if (q > 100) q = 100;
  if (q < 0)   q = 0;
  return (int8_t)q;
}

// --ByteToKbyteToMbytE-------
float formatBytesToFloat(size_t bytes) {
  if (bytes < 1024UL)                return (float)bytes;
  if (bytes < (1024UL * 1024UL))     return (float)(bytes / 1024.0);
  return (float)(bytes / 1024.0 / 1024.0);
}

void formatBytesToString(size_t bytes, char* out, size_t out_len) {
  if (out == nullptr || out_len == 0) return;
  if (bytes < 1024UL) {
    snprintf(out, out_len, "%lu B", (unsigned long)bytes);
  } else if (bytes < (1024UL * 1024UL)) {
    snprintf(out, out_len, "%.2f KB", bytes / 1024.0);
  } else if (bytes < (1024UL * 1024UL * 1024UL)) {
    snprintf(out, out_len, "%.2f MB", bytes / 1024.0 / 1024.0);
  } else {
    snprintf(out, out_len, "%.2f GB", bytes / 1024.0 / 1024.0 / 1024.0);
  }
}

// "0000-00:00:00" (days-hours:minutes:seconds)
void getUptime(char* out, size_t out_len) {
  if (out == nullptr || out_len == 0) return;
  unsigned long total_seconds = millis() / 1000UL;

  const unsigned long days  = total_seconds / 86400UL;
  total_seconds %= 86400UL;
  const unsigned long hours = total_seconds / 3600UL;
  total_seconds %= 3600UL;
  const unsigned long mins  = total_seconds / 60UL;
  const unsigned long secs  = total_seconds % 60UL;

  snprintf(out, out_len, "%04lu-%02lu:%02lu:%02lu", days, hours, mins, secs);
}

void deleteFile(const char* path) {
  if (path != nullptr) LittleFS.remove(path);
}

void initCleanBoardName() {
  copy_cstr(clean_board_name, sizeof(clean_board_name), ARDUINO_BOARD);
  char* cut = strstr(clean_board_name, "_GENERIC");
  if (cut != nullptr) *cut = '\0';
  size_t n = strlen(clean_board_name);
  while (n > 0 && clean_board_name[n - 1] == ' ') clean_board_name[--n] = '\0';
}
