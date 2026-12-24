#include "DisplayManager.h"
#include "config/Config.h"
#include <Wire.h>

DisplayManager::DisplayManager() : _oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1) {}

bool DisplayManager::begin(uint8_t initialBrightness) {
    Wire.begin(OLED_SDA, OLED_SCL);
    Wire.setClock(400000); // 400 kHz Fast I2C for smooth GIFs & games

    if (!_oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println("[OLED] SSD1306 allocation failed!");
        return false;
    }

    _oled.clearDisplay();
    _oled.setTextColor(SSD1306_WHITE);
    setBrightnessLevel(initialBrightness);
    _oled.display();

    Serial.println("[OLED] Initialized successfully.");
    return true;
}

void DisplayManager::showStatus(const String& title, const String& line1, const String& line2) {
    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setTextColor(SSD1306_WHITE);

    // Header bar
    _oled.fillRect(0, 0, SCREEN_WIDTH, 12, SSD1306_WHITE);
    _oled.setTextColor(SSD1306_BLACK);
    _oled.setCursor(4, 2);
    _oled.print(title);

    // Body lines
    _oled.setTextColor(SSD1306_WHITE);
    _oled.setCursor(0, 20);
    _oled.println(line1);
    if (line2.length() > 0) {
        _oled.setCursor(0, 36);
        _oled.println(line2);
    }
    _oled.display();
}

void DisplayManager::showProgress(const String& title, int percent) {
    percent = constrain(percent, 0, 100);
    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setTextColor(SSD1306_WHITE);

    _oled.setCursor(0, 8);
    _oled.println(title);

    // Progress bar outline & fill
    int barX = 4, barY = 28, barW = 120, barH = 14;
    _oled.drawRect(barX, barY, barW, barH, SSD1306_WHITE);
    int fillW = ((barW - 4) * percent) / 100;
    _oled.fillRect(barX + 2, barY + 2, fillW, barH - 4, SSD1306_WHITE);

    // Percentage label
    _oled.setCursor(52, 48);
    _oled.printf("%d%%", percent);
    _oled.display();
}

void DisplayManager::showMenu(const char* title, const char* const items[], uint8_t itemCount, uint8_t selectedIndex) {
    _oled.clearDisplay();
    _oled.setTextSize(1);

    // Top title bar
    _oled.fillRect(0, 0, SCREEN_WIDTH, 12, SSD1306_WHITE);
    _oled.setTextColor(SSD1306_BLACK);
    _oled.setCursor(4, 2);
    _oled.print(title);

    // Menu rows (up to 4 visible items)
    for (uint8_t i = 0; i < itemCount && i < 4; i++) {
        int y = 16 + (i * 12);
        if (i == selectedIndex) {
            _oled.fillRoundRect(0, y - 1, SCREEN_WIDTH, 11, 2, SSD1306_WHITE);
            _oled.setTextColor(SSD1306_BLACK);
        } else {
            _oled.setTextColor(SSD1306_WHITE);
        }
        _oled.setCursor(6, y + 1);
        _oled.print(items[i]);
    }
    _oled.display();
}

void DisplayManager::setBrightnessLevel(uint8_t level) {
    _brightnessLevel = level % 3;
    // SSD1306 contrast curve: 10 (Dim/Night), 115 (Indoor), 255 (Outdoor Max)
    uint8_t contrast = (_brightnessLevel == 0) ? 10 :
                       (_brightnessLevel == 1) ? 115 : 255;
    setRawContrast(contrast);
}

void DisplayManager::setRawContrast(uint8_t contrast) {
    _oled.ssd1306_command(SSD1306_SETCONTRAST);
    _oled.ssd1306_command(contrast);
}

void DisplayManager::powerOff() {
    _oled.ssd1306_command(SSD1306_DISPLAYOFF);
}

void DisplayManager::powerOn() {
    _oled.ssd1306_command(SSD1306_DISPLAYON);
}

Adafruit_SSD1306& DisplayManager::canvas() {
    return _oled;
}

void DisplayManager::clear() {
    _oled.clearDisplay();
}

void DisplayManager::render() {
    _oled.display();
}
