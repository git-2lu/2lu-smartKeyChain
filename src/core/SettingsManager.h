#pragma once
#include <Arduino.h>

struct KeychainSettings {
    uint8_t defaultGifIndex = 0;
    uint16_t animTimeoutSec = 15;
    bool autoCycle = false;
    uint8_t brightness      = 2; // 0 = Low, 1 = Med, 2 = High
    uint8_t volume          = 2; // 0 = Mute, 1 = Low, 2 = Med, 3 = High
};

class SettingsManager {
public:
    void begin(size_t maxGifCount);
    KeychainSettings& get();

    void cycleDefaultGif(int delta, size_t maxGifCount);
    void cycleTimeout(int delta);
    void toggleAutoCycle();
    void save();
    void cycleBrightness(int delta);
    void setBrightness(uint8_t level);
    void cycleVolume(int delta);
    void setVolume(uint8_t level);

private:
    KeychainSettings _data;
    bool _dirty = false;
};
