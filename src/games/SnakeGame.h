#pragma once
#include "games/IGame.h"

class SnakeGame : public IGame {
public:
    const char* name() const override { return "Snake"; }
    void init() override;
    void update(ButtonEvent ev) override;
    void draw(DisplayManager& oled) override;
    uint16_t score() const override { return _score; }
    bool isGameOver() const override { return _gameOver; }

private:
    struct Point {
        int8_t x;
        int8_t y;
    };

    static constexpr int8_t CELL_SIZE  = 4;
    static constexpr int8_t HUD_HEIGHT = 12;
    static constexpr int8_t GRID_W     = SCREEN_WIDTH / CELL_SIZE;                 // 32 cols
    static constexpr int8_t GRID_H     = (SCREEN_HEIGHT - HUD_HEIGHT) / CELL_SIZE; // 13 rows
    static constexpr uint16_t MAX_LEN  = 160;

    Point _body[MAX_LEN];
    uint16_t _length = 3;
    int8_t _dirX     = 1;
    int8_t _dirY     = 0;
    int8_t _nextDirX = 1;
    int8_t _nextDirY = 0;

    Point _food;
    uint16_t _score    = 0;
    uint16_t _best     = 0;
    bool _paused       = false;
    bool _gameOver     = false;
    uint32_t _lastStep = 0;

    void spawnFood();
    bool occupies(int8_t x, int8_t y) const;
};
