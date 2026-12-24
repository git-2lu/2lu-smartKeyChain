#pragma once
#include "games/IGame.h"

class FlappyGame : public IGame {
public:
    const char* name() const override { return "Flappy Bird"; }
    void init() override;
    void update(ButtonEvent ev) override;
    void draw(DisplayManager& oled) override;
    uint16_t score() const override { return _score; }
    bool isGameOver() const override { return _gameOver; }

private:
    struct Pipe {
        float x;
        int16_t gapY;
        bool scored;
    };

    static constexpr uint8_t PIPE_COUNT = 2;
    static constexpr int16_t BIRD_X     = 26;
    static constexpr int16_t BIRD_W     = 12;
    static constexpr int16_t BIRD_H     = 9;
    static constexpr int16_t PIPE_W     = 14;
    static constexpr int16_t GAP_H      = 24;

    float _birdY = 28.0f;
    float _velY  = 0.0f;
    Pipe _pipes[PIPE_COUNT];

    uint16_t _score    = 0;
    uint16_t _best     = 0;
    bool _started      = false;
    bool _gameOver     = false;
    uint32_t _lastTick = 0;

    void resetPipe(uint8_t idx, float startX);
    // void playBeep(uint16_t freq, uint16_t durationMs);
};
