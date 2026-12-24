#pragma once
#include <Arduino.h>
#include "DisplayManager.h"

class PowerManager {
public:
    static bool wokeFromDeepSleep();
    static void enterDeepSleep(DisplayManager& oled);
    static uint8_t getBatteryPercent();
};
