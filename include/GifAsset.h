#pragma once
#include <Arduino.h>

struct GifAsset {
    const char* name;                 // Displayed in your OLED menu (e.g., "Blinking Eyes")
    uint8_t width;                    // Frame width in pixels (e.g., 128 or 64)
    uint8_t height;                   // Frame height in pixels (e.g., 64)
    uint16_t frameCount;              // Total number of frames
    uint16_t frameDelayMs;            // Speed per frame (e.g., 60ms = ~16 FPS)
    const uint8_t* const* frames;     // Pointer to PROGMEM frame array
};
