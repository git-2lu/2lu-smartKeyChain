#include "games/SubwayGame.h"
#include "config/Config.h"

// 10x14 Running Stride A (Left foot forward, right arm back)
static const uint8_t PROGMEM RUNNER_RUN1[] = {
    0x1E, 0x00, // ...XXXX... (Head / Cap)
    0x1E, 0x00, // ...XXXX...
    0x0C, 0x00, // ....XX.... (Neck)
    0x3F, 0x00, // ..XXXXXX.. (Shoulders)
    0x7F, 0x80, // .XXXXXXXX. (Torso + Arms)
    0x5E, 0x80, // .X.XXXX.X. (Backpack)
    0x5E, 0x80, // .X.XXXX.X.
    0x1E, 0x00, // ...XXXX... (Waist)
    0x1E, 0x00, // ...XXXX...
    0x1C, 0x00, // ...XXX.... (Legs)
    0x18, 0x00, // ...XX..... (Left stride)
    0x18, 0x00, // ...XX.....
    0x1C, 0x00, // ...XXX....
    0x00, 0x00  // ..........
};

// 10x14 Running Stride B (Right foot forward, left arm back)
static const uint8_t PROGMEM RUNNER_RUN2[] = {
    0x1E, 0x00, // ...XXXX... (Head / Cap)
    0x1E, 0x00, // ...XXXX...
    0x0C, 0x00, // ....XX.... (Neck)
    0x3F, 0x00, // ..XXXXXX.. (Shoulders)
    0x7F, 0x80, // .XXXXXXXX. (Torso + Arms)
    0x5E, 0x80, // .X.XXXX.X. (Backpack)
    0x5E, 0x80, // .X.XXXX.X.
    0x1E, 0x00, // ...XXXX... (Waist)
    0x1E, 0x00, // ...XXXX...
    0x0E, 0x00, // ....XXX... (Legs)
    0x06, 0x00, // .....XX... (Right stride)
    0x06, 0x00, // .....XX...
    0x0E, 0x00, // ....XXX...
    0x00, 0x00  // ..........
};

// 10x14 Jumping Pose (Arms raised, knees tucked)
static const uint8_t PROGMEM RUNNER_JUMP[] = {
    0x42, 0x00, // .X....X... (Hands up)
    0x5E, 0x00, // .X.XXXX... (Head + Arms)
    0x3E, 0x00, // ..XXXXX...
    0x1E, 0x00, // ...XXXX... (Torso)
    0x1E, 0x00, // ...XXXX...
    0x1E, 0x00, // ...XXXX...
    0x3F, 0x00, // ..XXXXXX.. (Tucked knees)
    0x33, 0x00, // ..XX..XX..
    0x21, 0x00, // ..X....X.. (Feet)
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00
};

// 10x7 Rolling / Sliding Pose (Tucked low under high gates)
static const uint8_t PROGMEM RUNNER_ROLL[] = {
    0x1E, 0x00, // ...XXXX...
    0x3F, 0x00, // ..XXXXXX..
    0x7B, 0x80, // .XXXX.XXX.
    0x7F, 0x80, // .XXXXXXXX.
    0x3F, 0x00, // ..XXXXXX..
    0x1E, 0x00, // ...XXXX...
    0x00, 0x00
};


void SubwayGame::init() {
    _lane        = 1;
    _jumpUntil   = 0;
    _rollUntil   = 0;
    _score       = 0;
    _distAccum   = 0.0f;
    _speed       = 0.018f;
    _lastTick    = millis();
    _lastSpawn   = millis();
    _gameOver    = false;

    for (uint8_t i = 0; i < MAX_ENTITIES; i++) {
        _entities[i].active = false;
    }
}

// Perspective projection: converts (lane 0..2, depth z 0.0..1.0) into screen X coordinate
int16_t SubwayGame::laneCenterX(uint8_t lane, float z) const {
    // At horizon (z=0), lanes are tightly spaced near center (x = 52, 64, 76)
    // At player (z=1), lanes spread across full screen (x = 24, 64, 104)
    float halfSpread = 12.0f + (28.0f * z);
    int8_t offsetDir = static_cast<int8_t>(lane) - 1; // -1, 0, +1
    return static_cast<int16_t>(64.0f + (offsetDir * halfSpread));
}

void SubwayGame::spawnRow() {
    // Pick 1 or 2 lanes to populate so there is always at least 1 clear path
    uint8_t blockedLane = random(0, 3);
    ObstacleType obs = static_cast<ObstacleType>(random(1, 4)); // LOW_BARRIER, HIGH_GATE, or FULL_TRAIN

    for (uint8_t i = 0; i < MAX_ENTITIES; i++) {
        if (!_entities[i].active) {
            _entities[i] = { true, blockedLane, 0.0f, obs };
            break;
        }
    }

    // 60% chance to spawn a coin in one of the open lanes
    if (random(0, 100) < 60) {
        uint8_t coinLane = (blockedLane + random(1, 3)) % 3;
        for (uint8_t i = 0; i < MAX_ENTITIES; i++) {
            if (!_entities[i].active) {
                _entities[i] = { true, coinLane, 0.0f, ObstacleType::COIN };
                break;
            }
        }
    }
}

void SubwayGame::update(ButtonEvent ev) {
    if (_gameOver) {
        if (ev == ButtonEvent::SELECT_SHORT || ev == ButtonEvent::UP) {
            init();
        }
        return;
    }

    uint32_t now = millis();

    // Handle player controls immediately
    if (ev == ButtonEvent::LEFT && _lane > 0) {
        _lane--;
        beep(750, 20);
    } else if (ev == ButtonEvent::RIGHT && _lane < 2) {
        _lane++;
        beep(750, 20);
    } else if (ev == ButtonEvent::UP && now >= _jumpUntil) {
        _jumpUntil = now + ACTION_MS;
        _rollUntil = 0; // Cancel roll if jumping
        beep(1050, 35);
    } else if (ev == ButtonEvent::DOWN && now >= _rollUntil) {
        _rollUntil = now + ACTION_MS;
        _jumpUntil = 0; // Cancel jump if rolling
        beep(600, 35);
    }

    // Fixed ~33 FPS step (30ms)
    if (now - _lastTick < 30) return;
    _lastTick = now;

    // Distance score & gradual speed ramp
    _distAccum += _speed * 8.0f;
    if (_distAccum >= 1.0f) {
        uint16_t pts = static_cast<uint16_t>(_distAccum);
        _score += pts;
        _distAccum -= pts;
        if (_score > _best) _best = _score;
    }
    _speed = min(0.036f, 0.018f + (_score * 0.00012f));

    // Spawn new obstacle row periodically
    uint32_t spawnInterval = static_cast<uint32_t>(max(650, 1350 - static_cast<int>(_score) * 4));
    if (now - _lastSpawn >= spawnInterval) {
        _lastSpawn = now;
        spawnRow();
    }

    bool isJumping = (now < _jumpUntil);
    bool isRolling = (now < _rollUntil);

    // Advance entities along Z-axis and check collisions near player plane (z = 0.88 .. 1.04)
    for (uint8_t i = 0; i < MAX_ENTITIES; i++) {
        if (!_entities[i].active) continue;

        _entities[i].z += _speed;

        if (_entities[i].z >= 0.88f && _entities[i].z <= 1.04f && _entities[i].lane == _lane) {
            if (_entities[i].type == ObstacleType::COIN) {
                _entities[i].active = false;
                _score += 5;
                if (_score > _best) _best = _score;
                beep(1450, 30);
                continue;
            }

            bool dodged = false;
            if (_entities[i].type == ObstacleType::LOW_BARRIER && isJumping) dodged = true;
            if (_entities[i].type == ObstacleType::HIGH_GATE && isRolling) dodged = true;

            if (!dodged) {
                _gameOver = true;
                if (_score > _best) _best = _score;
                beep(220, 240);
                return;
            }
        }

        if (_entities[i].z > 1.15f) {
            _entities[i].active = false;
        }
    }
}

void SubwayGame::draw(DisplayManager& oled) {
    auto& gfx = oled.canvas();
    gfx.clearDisplay();
    gfx.setTextSize(1);
    gfx.setTextColor(SSD1306_WHITE);

    // Top HUD bar
    gfx.setCursor(2, 1);
    gfx.printf("SCR:%u", _score);
    gfx.setCursor(82, 1);
    gfx.printf("HI:%u", _best);
    gfx.drawLine(0, 10, SCREEN_WIDTH - 1, 10, SSD1306_WHITE);

    // Horizon line & 4 converging perspective track lines
    gfx.drawLine(0, HORIZON_Y, SCREEN_WIDTH - 1, HORIZON_Y, SSD1306_WHITE);
    gfx.drawLine(46, HORIZON_Y, 4,   SCREEN_HEIGHT - 1, SSD1306_WHITE);
    gfx.drawLine(58, HORIZON_Y, 44,  SCREEN_HEIGHT - 1, SSD1306_WHITE);
    gfx.drawLine(70, HORIZON_Y, 84,  SCREEN_HEIGHT - 1, SSD1306_WHITE);
    gfx.drawLine(82, HORIZON_Y, 124, SCREEN_HEIGHT - 1, SSD1306_WHITE);

    // Draw obstacles & coins scaled by depth Z
    for (uint8_t i = 0; i < MAX_ENTITIES; i++) {
        if (!_entities[i].active) continue;

        float z = _entities[i].z;
        int16_t cx = laneCenterX(_entities[i].lane, z);
        int16_t baseY = HORIZON_Y + static_cast<int16_t>((PLAYER_Y - HORIZON_Y) * z);
        int16_t w = max(4, static_cast<int>(6 + 22 * z));

        if (_entities[i].type == ObstacleType::COIN) {
            int16_t r = max(2, static_cast<int>(2 + 3 * z));
            gfx.drawCircle(cx, baseY - r - 1, r, SSD1306_WHITE);
        } else if (_entities[i].type == ObstacleType::LOW_BARRIER) {
            int16_t h = max(3, static_cast<int>(3 + 6 * z));
            gfx.fillRect(cx - w / 2, baseY - h, w, h, SSD1306_WHITE);
        } else if (_entities[i].type == ObstacleType::HIGH_GATE) {
            // Elevated overhead barrier (gap underneath for rolling)
            int16_t gateH = max(3, static_cast<int>(3 + 6 * z));
            int16_t lift  = max(3, static_cast<int>(3 + 7 * z));
            gfx.fillRect(cx - w / 2, baseY - lift - gateH, w, gateH, SSD1306_WHITE);
            gfx.drawLine(cx - w / 2, baseY - lift, cx - w / 2, baseY, SSD1306_WHITE);
            gfx.drawLine(cx + w / 2 - 1, baseY - lift, cx + w / 2 - 1, baseY, SSD1306_WHITE);
        } else if (_entities[i].type == ObstacleType::FULL_TRAIN) {
            int16_t h = max(5, static_cast<int>(5 + 14 * z));
            gfx.drawRect(cx - w / 2, baseY - h, w, h, SSD1306_WHITE);
            gfx.drawLine(cx - w / 2, baseY - h, cx + w / 2 - 1, baseY, SSD1306_WHITE);
        }
    }

    // Draw animated human runner character (freeze animation on Game Over)
    uint32_t now = millis();
    int16_t px = laneCenterX(_lane, 1.0f);
    bool isJumping = !_gameOver && (now < _jumpUntil);
    bool isRolling = !_gameOver && (now < _rollUntil);

    if (isJumping) {
        gfx.drawLine(px - 4, PLAYER_Y, px + 4, PLAYER_Y, SSD1306_WHITE);
        gfx.drawBitmap(px - 5, PLAYER_Y - 23, RUNNER_JUMP, 10, 14, SSD1306_WHITE);
    } else if (isRolling) {
        gfx.drawBitmap(px - 5, PLAYER_Y - 6, RUNNER_ROLL, 10, 7, SSD1306_WHITE);
    } else {
        const uint8_t* runSprite = (!_gameOver && ((now / 110) % 2 == 0)) ? RUNNER_RUN1 : RUNNER_RUN2;
        gfx.drawBitmap(px - 5, PLAYER_Y - 13, runSprite, 10, 14, SSD1306_WHITE);
    }

    if (_gameOver) {
        gfx.fillRoundRect(20, 22, 88, 28, 3, SSD1306_BLACK);
        gfx.drawRoundRect(20, 22, 88, 28, 3, SSD1306_WHITE);
        gfx.setCursor(37, 26);
        gfx.print("CRASHED!");
        gfx.setCursor(25, 38);
        gfx.print("Sel:Retry Hold:Ex");
    }

    gfx.display();
}
