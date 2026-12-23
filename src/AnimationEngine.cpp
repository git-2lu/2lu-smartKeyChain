#include "AnimationEngine.h"
#include "GifRegistry.h"
#include "Config.h"

void AnimationEngine::update(DisplayManager& oled) {
    if (GIF_COUNT == 0) return;

    const GifAsset& gif = GIF_LIBRARY[_currentIdx];
    uint32_t now = millis();

    if (now - _lastFrameMs >= gif.frameDelayMs) {
        _lastFrameMs = now;

        auto& gfx = oled.canvas();
        gfx.clearDisplay();

        // Automatically center the GIF on the 128x64 OLED
        int16_t x = (SCREEN_WIDTH - gif.width) / 2;
        int16_t y = (SCREEN_HEIGHT - gif.height) / 2;

        gfx.drawBitmap(x, y, gif.frames[_frameIdx], gif.width, gif.height, SSD1306_WHITE);
        gfx.display();

        _frameIdx = (_frameIdx + 1) % gif.frameCount;
    }
}

void AnimationEngine::next() {
    select((_currentIdx + 1) % GIF_COUNT);
}

void AnimationEngine::prev() {
    select((_currentIdx + GIF_COUNT - 1) % GIF_COUNT);
}

void AnimationEngine::select(size_t index) {
    if (index < GIF_COUNT) {
        _currentIdx = index;
        _frameIdx = 0;
        _lastFrameMs = 0; // Draw first frame immediately
    }
}

size_t AnimationEngine::count() const { return GIF_COUNT; }
size_t AnimationEngine::currentIndex() const { return _currentIdx; }
const char* AnimationEngine::getName(size_t index) const {
    return (index < GIF_COUNT) ? GIF_LIBRARY[index].name : "";
}
