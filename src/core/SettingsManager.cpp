#include "SettingsManager.h"
#include "config/Config.h"
#include <Preferences.h>

static Preferences prefs;
static const uint16_t TIMEOUT_PRESETS[] = { 5, 10, 15, 30, 60 };
static constexpr size_t PRESET_COUNT = sizeof(TIMEOUT_PRESETS) / sizeof(TIMEOUT_PRESETS[0]);

void SettingsManager::begin(size_t maxGifCount) {
    prefs.begin("keychain", true); // Read-only mode first
    _data.defaultGifIndex = prefs.getUChar("defGif", 0);
    _data.animTimeoutSec  = prefs.getUShort("timeout", DEFAULT_TIMEOUT_SEC);
    _data.autoCycle       = prefs.getBool("cycle", false);
    _data.brightness      = prefs.getUChar("bright", 2);
    _data.volume = prefs.getChar("volume", 2);
    _data.flappyBest = prefs.getUShort("FlappyBest", 0);
    _data.snakeBest  = prefs.getUShort("SnakeBest", 0);
    _data.subwayBest = prefs.getUShort("SubwayBest", 0);
    prefs.end();

    if (_data.brightness > 2) {
        _data.brightness = 2;
    }

    if(_data.volume > 3){
        _data.volume = 3;
    }

    // Guard against out-of-bounds index if GIFs were removed
    if (maxGifCount > 0 && _data.defaultGifIndex >= maxGifCount) {
        _data.defaultGifIndex = 0;
    }
    _dirty = false;
}

KeychainSettings& SettingsManager::get() {
    return _data;
}

void SettingsManager::cycleDefaultGif(int delta, size_t maxGifCount) {
    if (maxGifCount == 0) return;
    int next = (static_cast<int>(_data.defaultGifIndex) + delta + maxGifCount) % maxGifCount;
    _data.defaultGifIndex = static_cast<uint8_t>(next);
    _dirty = true;
}

void SettingsManager::cycleTimeout(int delta) {
    size_t idx = 0;
    for (size_t i = 0; i < PRESET_COUNT; i++) {
        if (TIMEOUT_PRESETS[i] == _data.animTimeoutSec) {
            idx = i;
            break;
        }
    }
    idx = (idx + delta + PRESET_COUNT) % PRESET_COUNT;
    _data.animTimeoutSec = TIMEOUT_PRESETS[idx];
    _dirty = true;
}

void SettingsManager::toggleAutoCycle() {
    _data.autoCycle = !_data.autoCycle;
    _dirty = true;
}

void SettingsManager::cycleBrightness(int delta) {
    int next = (static_cast<int>(_data.brightness) + delta + 3) % 3;
    _data.brightness = static_cast<uint8_t>(next);
    _dirty = true;
}

void SettingsManager::setBrightness(uint8_t level) {
    uint8_t clamped = level % 3;
    if (_data.brightness != clamped) {
        _data.brightness = clamped;
        _dirty = true;
    }
}

void SettingsManager::save() {
    if (!_dirty) return;
    prefs.begin("keychain", false); // Read-write mode
    prefs.putUChar("defGif", _data.defaultGifIndex);
    prefs.putUShort("timeout", _data.animTimeoutSec);
    prefs.putBool("cycle", _data.autoCycle);
    prefs.putUChar("bright", _data.brightness);
    prefs.putChar("volume", _data.volume);
    prefs.putUShort("FlappyBest", _data.flappyBest);
    prefs.putUShort("SnakeBest",  _data.snakeBest);
    prefs.putUShort("SubwayBest", _data.subwayBest);
    prefs.end();
    _dirty = false;
    Serial.println("[Settings] Saved to NVS.");
}

void SettingsManager::cycleVolume(int delta) {
    int next = (static_cast<int>(_data.volume) + delta + 4) % 4;
    _data.volume = static_cast<uint8_t>(next);
    _dirty = true;
}

void SettingsManager::setVolume(uint8_t level) {
    uint8_t clamped = level % 4;
    if (_data.volume != clamped) {
        _data.volume = clamped;
        _dirty = true;
    }
}

bool SettingsManager::updateHighScore(uint8_t gameIndex, uint16_t newScore) {
    uint16_t* target = nullptr;
    if (gameIndex == 0) target = &_data.flappyBest;
    else if (gameIndex == 1) target = &_data.snakeBest;
    else if (gameIndex == 2) target = &_data.subwayBest;

    if (target && newScore > *target) {
        *target = newScore;
        _dirty = true;
        return true;
    }
    return false;
}