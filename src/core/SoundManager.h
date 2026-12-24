#pragma once
#include <Arduino.h>
#include "config/Config.h"

class SoundManager {
public:
    static void begin();
    static void setVolumeLevel(uint8_t level); // 0 = Mute, 1 = Low, 2 = Med, 3 = High
    static uint8_t getVolumeLevel() { return _volLevel; }

    static void play(uint16_t freq, uint16_t durationMs);
    static void stop();
    static void update(); // Call once per loop() to auto-stop finished tones

private:
    static constexpr uint8_t LEDC_CHANNEL = 0;
    static constexpr uint8_t LEDC_RES_BITS = 8;

    static uint8_t _volLevel;
    static uint32_t _stopAtMs;
    static bool _playing;
};
