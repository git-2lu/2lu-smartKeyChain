#pragma once
#include "games/IGame.h"

class SubwayGame : public IGame {
public:
    const char* name() const override { return "Subway Surf"; }
    void init() override;
    void update(ButtonEvent ev) override;
    void draw(DisplayManager& oled) override;
    uint16_t score() const override { return _score; }
    bool isGameOver() const override { return _gameOver; }

private:
    enum class ObstacleType : uint8_t {
        NONE = 0,
        LOW_BARRIER,  // Must JUMP (UP) over
        HIGH_GATE,    // Must ROLL/SLIDE (DOWN) under
        FULL_TRAIN,   // Must DODGE (LEFT/RIGHT) around
        COIN          // Collectible (+5 score)
    };

    struct Entity {
        bool active;
        uint8_t lane;       // 0 = Left, 1 = Center, 2 = Right
        float z;            // 0.0 (horizon) -> 1.0 (player plane) -> 1.2 (off-screen)
        ObstacleType type;
    };

    static constexpr uint8_t MAX_ENTITIES  = 6;
    static constexpr int16_t HORIZON_Y     = 14;
    static constexpr int16_t PLAYER_Y      = 58;
    static constexpr uint32_t ACTION_MS    = 520; // Jump / Roll duration

    Entity _entities[MAX_ENTITIES];
    int8_t _lane         = 1;     // Start in center lane
    uint32_t _jumpUntil  = 0;
    uint32_t _rollUntil  = 0;
    bool _hasBoard       = false; // Hoverboard shield
    uint16_t _nextBoardAt = 20;

    uint16_t _score      = 0;
    float _distAccum     = 0.0f;
    float _speed         = 0.018f;
    uint32_t _lastTick   = 0;
    uint32_t _lastSpawn  = 0;
    bool _gameOver       = false;

    int16_t laneCenterX(uint8_t lane, float z) const;
    void spawnRow();
};
