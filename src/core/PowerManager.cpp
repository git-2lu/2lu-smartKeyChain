#include "PowerManager.h"
#include "config/Config.h"
#include <esp_sleep.h>
#include <driver/gpio.h>
#include <LittleFS.h>
#include "core/SoundManager.h"

bool PowerManager::wokeFromDeepSleep() {
    gpio_num_t wakePin = static_cast<gpio_num_t>(BTN_SELECT);
    gpio_hold_dis(wakePin);
    gpio_deep_sleep_hold_dis();
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO;
}

void PowerManager::enterDeepSleep(DisplayManager& oled) {
    Serial.println("[Power] Turning off OLED and entering Deep Sleep...");
    Serial.flush();

    // 1. Blank and power down the OLED panel
    oled.canvas().clearDisplay();
    oled.canvas().display();
    oled.canvas().ssd1306_command(SSD1306_DISPLAYOFF);

    // 2. Wait until SELECT button is released
    while (digitalRead(BTN_SELECT) == LOW) {
        delay(10);
    }
    delay(50);

    // 3. Keep internal pull-up active during Deep Sleep so GPIO 4 stays HIGH until pressed
    gpio_num_t wakePin = static_cast<gpio_num_t>(BTN_SELECT);
    gpio_pullup_en(wakePin);
    gpio_pulldown_dis(wakePin);
    gpio_hold_en(wakePin);
    gpio_deep_sleep_hold_en();

    // 4. Arm GPIO 4 to wake ESP32-C3 when pulled LOW
    esp_deep_sleep_enable_gpio_wakeup(1ULL << BTN_SELECT, ESP_GPIO_WAKEUP_GPIO_LOW);
    LittleFS.end();
    SoundManager::stop();
    esp_deep_sleep_start();
}

uint8_t PowerManager::getBatteryPercent() {
    return 100;
}
