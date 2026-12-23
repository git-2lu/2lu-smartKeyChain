#pragma once
#include <Arduino.h>

class WifiManager {
public:
    static bool connect(const char* ssid, const char* password, uint8_t channel = 0, uint32_t timeoutMs = 15000);
    static void disconnect();
    static bool isConnected();
};
