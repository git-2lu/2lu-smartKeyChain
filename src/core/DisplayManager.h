#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

class DisplayManager {
public:
    DisplayManager();

    bool begin(uint8_t initialBrightness = 2);
    void showStatus(const String& title, const String& line1, const String& line2 = "");
    void showProgress(const String& title, int percent);
    void showMenu(const char* title, const char* const items[], uint8_t itemCount, uint8_t selectedIndex);

    Adafruit_SSD1306& canvas();
    void clear();
    void render();

    // Power & Brightness Control (0 = Low, 1 = Med, 2 = High)
    void powerOff();
    void powerOn();
    void setBrightnessLevel(uint8_t level);
    void setRawContrast(uint8_t contrast);
    uint8_t getBrightnessLevel() const { return _brightnessLevel; }

private:
    Adafruit_SSD1306 _oled;
    uint8_t _brightnessLevel = 2;
};
