#include <Arduino.h>
#include <WiFi.h>
#include "config/Config.h"
#include "core/DisplayManager.h"
#include "core/InputManager.h"
#include "media/AnimationEngine.h"
#include "core/SettingsManager.h"
#include "connectivity/OtaUpdater.h"
#include "core/PowerManager.h"
#include "ui/UIManager.h"
#include "core/SoundManager.h"

DisplayManager  oled;
InputManager    input;
AnimationEngine animEngine;
SettingsManager settings;
OtaUpdater      ota(FW_VERSION, VERSION_JSON_URL);
UIManager       ui(oled, animEngine, settings, ota);

void setup() {
    Serial.begin(115200);

    // Keep Wi-Fi radio completely off on boot to save battery
    WiFi.mode(WIFI_OFF);

    // 1. Initialize buttons
    input.begin();

    // 2. Initialize Sound
    SoundManager::begin();
    SoundManager::setVolumeLevel(settings.get().volume);

    // 2. Mount LittleFS and scan /gifs/*.kgif BEFORE loading settings
    //    (so settings.begin() knows the exact GIF count to clamp defaultGifIndex)
    animEngine.begin();

    // 3. Load saved GIF index, timeout, auto-cycle & brightness from NVS
    settings.begin(animEngine.count());

    // 4. Initialize OLED display with saved brightness level
    if (!oled.begin(settings.get().brightness)) {
        Serial.println("[Boot] OLED init failed! Halting.");
        while (true) delay(100);
    }

    // 5. Check if user woke the keychain by holding SELECT (>= 800ms)
    bool openMenuOnWake = false;
    if (PowerManager::wokeFromDeepSleep() && input.isSelectHeld()) {
        uint32_t holdStart = millis();
        while (input.isSelectHeld()) {
            if (millis() - holdStart >= LONG_PRESS_MS) {
                openMenuOnWake = true;
                break;
            }
            delay(10);
        }
    }

    Serial.printf("[Boot] Keychain OS v%s started (%s) | GIFs: %u | Free FS: %u KB\n",
                  FW_VERSION,
                  openMenuOnWake ? "Menu Mode" : "Animation Mode",
                  static_cast<unsigned>(animEngine.count()),
                  static_cast<unsigned>(animEngine.getFreeBytes() / 1024));

    // 6. Start UIManager in Animation Player or Main Menu
    ui.begin(openMenuOnWake);
}

void loop() {
    SoundManager::update();
    ButtonEvent ev = input.poll();
    ui.update(ev);
}
