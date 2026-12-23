#pragma once
#include <Arduino.h>
#include "DisplayManager.h"

class AnimationEngine {
public:
    void update(DisplayManager& oled);
    void next();
    void prev();
    void select(size_t index);

    size_t count() const;
    size_t currentIndex() const;
    const char* getName(size_t index) const;

private:
    size_t _currentIdx = 0;
    uint16_t _frameIdx = 0;
    uint32_t _lastFrameMs = 0;
};
