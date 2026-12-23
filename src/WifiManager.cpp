#include "WifiManager.h"
#include <WiFi.h>

bool WifiManager::connect(const char* ssid, const char* password, uint8_t channel, uint32_t timeoutMs) {
    if (WiFi.status() == WL_CONNECTED) {
        return true;
    }

    WiFi.mode(WIFI_STA);
    if (channel > 0) {
        WiFi.begin(ssid, password, channel);
    } else {
        WiFi.begin(ssid, password);
    }

    Serial.printf("[WiFi] Connecting to %s", ssid);
    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeoutMs) {
        delay(250);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WiFi] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
        return true;
    }

    Serial.println("[WiFi] Connection failed.");
    WiFi.mode(WIFI_OFF);
    return false;
}

void WifiManager::disconnect() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    Serial.println("[WiFi] turned off.");
}

bool WifiManager::isConnected() {
    return WiFi.status() == WL_CONNECTED;
}
