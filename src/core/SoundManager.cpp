#include "core/SoundManager.h"

uint8_t SoundManager::_volLevel  = 2; // Default Medium
uint32_t SoundManager::_stopAtMs = 0;
bool SoundManager::_playing      = false;

void SoundManager::begin() {
    ledcAttach(BUZZER_PIN, 2000, LEDC_RES_BITS);
    ledcWrite(BUZZER_PIN, 0);
}

void SoundManager::setVolumeLevel(uint8_t level) {
    _volLevel = level % 4; // 0=Mute, 1=Low, 2=Med, 3=High
}

void SoundManager::play(uint16_t freq, uint16_t durationMs) {
    if (!ENABLE_BUZZER || _volLevel == 0 || freq == 0) return;

    // Duty cycle mapping (0..255): 50% (128) is max acoustic output on a piezo
    uint8_t duty = (_volLevel == 1) ? 16 :
                   (_volLevel == 2) ? 64 : 128;

    ledcChangeFrequency(BUZZER_PIN, freq, LEDC_RES_BITS);
    ledcWrite(BUZZER_PIN, duty);
    _stopAtMs = millis() + durationMs;
    _playing = true;
}

void SoundManager::stop() {
    ledcWrite(BUZZER_PIN, 0);
    _playing = false;
}

void SoundManager::update() {
    if (_playing && millis() >= _stopAtMs) {
        stop();
    }
}
