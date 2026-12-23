#include "SettingsManager.h"
#include "Config.h"
#include <Preferences.h>

static Preferences prefs;
static const uint16_t TIMEOUT_PRESETS[] = { 5, 10, 15, 30, 60 };
static constexpr size_t PRESET_COUNT = sizeof(TIMEOUT_PRESETS) / sizeof(TIMEOUT_PRESETS[0]);

void SettingsManager::begin(size_t maxGifCount) {
    prefs.begin("keychain", true); // Read-only mode first
    _data.defaultGifIndex = prefs.getUChar("defGif", 0);
    _data.animTimeoutSec  = prefs.getUShort("timeout", DEFAULT_TIMEOUT_SEC);
    _data.autoCycle       = prefs.getBool("cycle", false);
    prefs.end();

    // Guard against out-of-bounds index if GIFs were removed in an OTA update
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

void SettingsManager::save() {
    if (!_dirty) return;
    prefs.begin("keychain", false); // Read-write mode
    prefs.putUChar("defGif", _data.defaultGifIndex);
    prefs.putUShort("timeout", _data.animTimeoutSec);
    prefs.putBool("cycle", _data.autoCycle);
    prefs.end();
    _dirty = false;
    Serial.println("[Settings] Saved to NVS.");
}
