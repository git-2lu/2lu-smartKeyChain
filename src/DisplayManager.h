#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

class DisplayManager {
public:
    DisplayManager();
    bool begin();

    // High-level UI screens
    void showStatus(const String& title, const String& line1 = "", const String& line2 = "");
    void showProgress(const String& title, int percent);
    void showMenu(const char* title, const char* const items[], uint8_t itemCount, uint8_t selectedIndex);

    // Direct canvas access for animations
    Adafruit_SSD1306& canvas();
    void clear();
    void render();

private:
    Adafruit_SSD1306 _oled;
};
