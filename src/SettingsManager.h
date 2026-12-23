#pragma once
#include <Arduino.h>

struct KeychainSettings {
    uint8_t defaultGifIndex = 0;
    uint16_t animTimeoutSec = 15;
    bool autoCycle = false;
};

class SettingsManager {
public:
    void begin(size_t maxGifCount);
    KeychainSettings& get();

    void cycleDefaultGif(int delta, size_t maxGifCount);
    void cycleTimeout(int delta);
    void toggleAutoCycle();
    void save();

private:
    KeychainSettings _data;
    bool _dirty = false;
};
