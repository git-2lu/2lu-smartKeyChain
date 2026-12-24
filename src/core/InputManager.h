#pragma once
#include <Arduino.h>

enum class ButtonEvent {
    NONE,
    UP,
    DOWN,
    LEFT,
    RIGHT,
    SELECT_SHORT,
    SELECT_LONG
};

class InputManager {
public:
    void begin();
    ButtonEvent poll();
    bool isSelectHeld() const; // Useful on wake-up to detect long hold

private:
    struct ButtonState {
        uint8_t pin;
        bool lastReading = HIGH;
        bool stableState = HIGH;
        uint32_t lastDebounceMs = 0;
        uint32_t pressedAtMs = 0;
        bool longTriggered = false;
    };

    ButtonState _buttons[5];
};
