#pragma once
#include <Arduino.h>
#include <config/Config.h>
#include "core/DisplayManager.h"
#include "core/InputManager.h"
#include "core/SoundManager.h"

class IGame {
public:
    virtual ~IGame() = default;
    virtual const char* name() const = 0;
    virtual void init() = 0;
    virtual void update(ButtonEvent ev) = 0;
    virtual void draw(DisplayManager& oled) = 0;
    virtual uint16_t score() const = 0;
    virtual bool isGameOver() const = 0;

    uint16_t best() const { return _best; }
    void setBest(uint16_t b) { _best = b; }
protected:
    uint16_t _best = 0;
    void beep(uint16_t freq, uint16_t durationMs) {
        if (ENABLE_BUZZER) {
            noTone(BUZZER_PIN);
            SoundManager::play(freq, durationMs);
        }
    }
};
