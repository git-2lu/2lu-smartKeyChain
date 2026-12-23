// #include <Arduino.h>
// #include "Config.h"
// #include "WiFiManager.h"
// #include "OtaUpdater.h"

// OtaUpdater ota(FW_VERSION, VERSION_JSON_URL);

// void performOtaFlow() {
//     if (WifiManager::connect(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL)) {
//         ota.checkAndUpdate();
//         WifiManager::disconnect();
//     }
// }

// void setup() {
//     Serial.begin(115200);
//     delay(500);

//     Serial.println("\n=== ESP32-C3 Keychain Boot ===");
//     performOtaFlow();
//     Serial.println("Type 'u' in Serial Monitor to re-check for updates.");
// }

// void loop() {
//     if (Serial.available()) {
//         char cmd = Serial.read();
//         if (cmd == 'u' || cmd == 'U') {
//             performOtaFlow();
//         }
//     }
// }




// #include <Arduino.h>
// #include "Config.h"
// #include "DisplayManager.h"

// DisplayManager display;

// const char* menuItems[] = {
//     "Animations",
//     "Check OTA Update",
//     "Firmware Info"
// };

// void setup() {
//     Serial.begin(115200);
//     if (!display.begin()) {
//         for (;;);
//     }

//     // 1. Test Status Screen
//     display.showStatus("KEYCHAIN OS", "Booting v" + String(FW_VERSION), "Display Ready!");
//     delay(1500);

//     // 2. Test Progress Bar (Will be used by OtaUpdater)
//     for (int p = 0; p <= 100; p += 20) {
//         display.showProgress("Simulated OTA...", p);
//         delay(250);
//     }

//     // 3. Test Menu Layout
//     display.showMenu("MAIN MENU", menuItems, 3, 0);
// }

// void loop() {
// }


// #include <Arduino.h>
// #include "Config.h"
// #include "DisplayManager.h"
// #include "AnimationEngine.h"

// DisplayManager oled;          // 1. Hardware & canvas owner
// AnimationEngine animEngine;   // 2. Frame & timing controller

// void setup() {
//     Serial.begin(115200);
//     if (!oled.begin()) {
//         while (true) delay(100);
//     }
// }

// void loop() {
//     // 3. Pass oled to animEngine on every loop tick (non-blocking)
//     animEngine.update(oled);
// }


// #include <Arduino.h>
// #include "Config.h"
// #include "InputManager.h"

// InputManager input;

// void setup() {
//     Serial.begin(115200);
//     input.begin();
//     Serial.println("InputManager Ready! Press or hold buttons in Wokwi...");
// }

// void loop() {
//     ButtonEvent ev = input.poll();
//     if (ev == ButtonEvent::UP)           Serial.println("Event: UP");
//     if (ev == ButtonEvent::DOWN)         Serial.println("Event: DOWN");
//     if (ev == ButtonEvent::LEFT)         Serial.println("Event: LEFT");
//     if (ev == ButtonEvent::RIGHT)        Serial.println("Event: RIGHT");
//     if (ev == ButtonEvent::SELECT_SHORT) Serial.println("Event: SELECT_SHORT");
//     if (ev == ButtonEvent::SELECT_LONG)  Serial.println("Event: SELECT_LONG (800ms)");
// }


// #include <Arduino.h>
// #include "Config.h"
// #include "DisplayManager.h"
// #include "InputManager.h"
// #include "SettingsManager.h"
// #include "PowerManager.h"

// DisplayManager oled;
// InputManager input;
// SettingsManager settings;

// void showCurrentSettings() {
//     auto& cfg = settings.get();
//     String line1 = "DefGIF: #" + String(cfg.defaultGifIndex) + " | " + String(cfg.animTimeoutSec) + "s";
//     String line2 = "Cycle: " + String(cfg.autoCycle ? "ON" : "OFF") + " | SEL=Sleep";
//     oled.showStatus(
//         PowerManager::wokeFromDeepSleep() ? "Woke from Sleep!" : "Cold Boot",
//         line1,
//         line2
//     );
// }

// void setup() {
//     Serial.begin(115200);
//     delay(300);

//     input.begin();
//     if (!oled.begin()) {
//         while (true) delay(100);
//     }

//     // Load saved settings from NVS (assume 3 sample GIFs)
//     settings.begin(3);

//     Serial.printf("[Test] Wake Cause: %s\n", PowerManager::wokeFromDeepSleep() ? "GPIO Deep Sleep Wake" : "Power-On Reset");
//     Serial.printf("[Test] Loaded NVS -> defGif=%d, timeout=%ds, autoCycle=%d\n",
//                   settings.get().defaultGifIndex,
//                   settings.get().animTimeoutSec,
//                   settings.get().autoCycle);

//     showCurrentSettings();
// }

// void loop() {
//     ButtonEvent ev = input.poll();

//     if (ev == ButtonEvent::UP) {
//         settings.cycleDefaultGif(1, 3);
//         showCurrentSettings();
//     } else if (ev == ButtonEvent::DOWN) {
//         settings.cycleTimeout(1);
//         showCurrentSettings();
//     } else if (ev == ButtonEvent::RIGHT) {
//         settings.toggleAutoCycle();
//         showCurrentSettings();
//     } else if (ev == ButtonEvent::SELECT_SHORT) {
//         // Save modified settings to NVS, then enter Deep Sleep
//         settings.save();
//         oled.showStatus("Sleeping...", "Press SELECT (GPIO 4)", "to wake up!");
//         delay(1000);
//         PowerManager::enterDeepSleep(oled);
//     }
// }



#include <Arduino.h>
#include <WiFi.h>
#include "Config.h"
#include "DisplayManager.h"
#include "InputManager.h"
#include "AnimationEngine.h"
#include "SettingsManager.h"
#include "OtaUpdater.h"
#include "PowerManager.h"
#include "UIManager.h"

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

    // 1. Initialize buttons & OLED display
    input.begin();
    if (!oled.begin()) {
        Serial.println("[Boot] OLED init failed! Halting.");
        while (true) delay(100);
    }

    // 2. Load saved GIF index, timeout & auto-cycle settings from NVS
    settings.begin(animEngine.count());

    // 3. Check if user woke the keychain by holding SELECT (>= 800ms)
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

    Serial.printf("[Boot] Keychain OS v%s started (%s)\n",
                  FW_VERSION,
                  openMenuOnWake ? "Menu Mode" : "Animation Mode");

    // 4. Start UIManager in Animation Player or Main Menu
    ui.begin(openMenuOnWake);
}

void loop() {
    ButtonEvent ev = input.poll();
    ui.update(ev);
}
