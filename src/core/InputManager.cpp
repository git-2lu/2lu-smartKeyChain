#include "InputManager.h"
#include "config/Config.h"

void InputManager::begin() {
    uint8_t pins[5] = { BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_SELECT };
    for (int i = 0; i < 5; i++) {
        _buttons[i].pin = pins[i];
        pinMode(pins[i], INPUT_PULLUP);
        bool current = digitalRead(pins[i]);
        _buttons[i].lastReading = current;
        _buttons[i].stableState = current;
    }
}

bool InputManager::isSelectHeld() const {
    return digitalRead(BTN_SELECT) == LOW;
}

ButtonEvent InputManager::poll() {
    uint32_t now = millis();

    for (int i = 0; i < 5; i++) {
        ButtonState& btn = _buttons[i];
        bool reading = digitalRead(btn.pin);

        if (reading != btn.lastReading) {
            btn.lastDebounceMs = now;
            btn.lastReading = reading;
        }

        if ((now - btn.lastDebounceMs) >= DEBOUNCE_MS) {
            // Button state just changed after debounce
            if (reading != btn.stableState) {
                btn.stableState = reading;

                if (btn.stableState == LOW) {
                    // Button pressed down
                    btn.pressedAtMs = now;
                    btn.longTriggered = false;

                    // Directional buttons trigger immediately on press
                    if (btn.pin == BTN_UP)    return ButtonEvent::UP;
                    if (btn.pin == BTN_DOWN)  return ButtonEvent::DOWN;
                    if (btn.pin == BTN_LEFT)  return ButtonEvent::LEFT;
                    if (btn.pin == BTN_RIGHT) return ButtonEvent::RIGHT;
                } else {
                    // Button released: if SELECT wasn't held long, emit SHORT press
                    if (btn.pin == BTN_SELECT && !btn.longTriggered) {
                        return ButtonEvent::SELECT_SHORT;
                    }
                }
            }

            // While SELECT is held down, check if it crossed LONG_PRESS_MS
            if (btn.pin == BTN_SELECT && btn.stableState == LOW && !btn.longTriggered) {
                if ((now - btn.pressedAtMs) >= LONG_PRESS_MS) {
                    btn.longTriggered = true;
                    return ButtonEvent::SELECT_LONG;
                }
            }
        }
    }

    return ButtonEvent::NONE;
}
