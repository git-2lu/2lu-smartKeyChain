#pragma once

#include <Arduino.h>

#define FW_VERSION "1.0.0"

// OLED Display Config (Matches diagram.json)
constexpr uint8_t OLED_SDA     = 8;
constexpr uint8_t OLED_SCL     = 9;
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr uint8_t SCREEN_WIDTH     = 128;
constexpr uint8_t SCREEN_HEIGHT     = 64;

// Wokwi virtual Wi-Fi credentials
constexpr char WIFI_SSID[] = "Wokwi-GUEST";
constexpr char WIFI_PASS[] = "";
constexpr uint8_t WIFI_CHANNEL = 6;

// Public GitHub raw URL pointing to your version.json
constexpr char VERSION_JSON_URL[] = "https://raw.githubusercontent.com/git-2lu/2lu-smartKeyChain/refs/heads/main/version.json";


// Button Pins (Active LOW with INPUT_PULLUP, matches diagram.json)
constexpr uint8_t BTN_UP     = 0;
constexpr uint8_t BTN_DOWN   = 1;
constexpr uint8_t BTN_LEFT   = 2;
constexpr uint8_t BTN_RIGHT  = 3;
constexpr uint8_t BTN_SELECT = 4; // Also RTC deep-sleep wake pin

constexpr uint8_t BUZZER_PIN = 7;
constexpr bool    ENABLE_BUZZER = true; // Set false to mute all games/alarms

constexpr uint32_t DEBOUNCE_MS   = 30;
constexpr uint32_t LONG_PRESS_MS = 800;

// Power & Timeout Defaults
constexpr uint32_t MENU_INACTIVITY_MS  = 30000; // Auto-sleep after 30s idle in menus
constexpr uint16_t DEFAULT_TIMEOUT_SEC = 15;    // Default animation playback duration
