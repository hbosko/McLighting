#pragma once
#ifdef ENABLE_UDP

#include "UDP_indexHTML.h"

constexpr uint16_t UDP_LOCAL_PORT     = 4210;
constexpr uint16_t UDP_DEFAULT_PORT   = 4211;
constexpr uint32_t UDP_BEACON_MS      = 60000;
constexpr size_t   UDP_MAX_PACKET     = 1024;

enum UdpMode : uint8_t {
  UDP_MODE_OFF        = 0,
  UDP_MODE_LISTEN     = 1, // Slave
  UDP_MODE_BROADCAST  = 2  // Master
};

struct DiscoveredDevice {
  char ip[16];
  char type[64];
  uint32_t lastSeen;
};

#ifndef MAX_DISCOVERED_DEVICES
  #define MAX_DISCOVERED_DEVICES 10
#endif


#endif
