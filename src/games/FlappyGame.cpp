#include "games/FlappyGame.h"
#include "config/Config.h"

// 12x9 monochrome bird bitmap
static const uint8_t PROGMEM BIRD_SPRITE[] = {
    0x07, 0x00, // .....XXX....
    0x18, 0x80, // ...XX...X...
    0x20, 0x40, // ..X......X..
    0x40, 0xA0, // .X......X.X.
    0x78, 0xF0, // .XXXX...XXXX
    0x44, 0x20, // .X...X....X.
    0x22, 0x40, // ..X...X..X..
    0x19, 0x80, // ...XX..XX...
    0x07, 0x00  // .....XXX....
};

void FlappyGame::resetPipe(uint8_t idx, float startX) {
    _pipes[idx].x = startX;
    // Keep gap safely within playable screen bounds (y = 14 .. 48)
    _pipes[idx].gapY = random(14, SCREEN_HEIGHT - GAP_H - 10);
    _pipes[idx].scored = false;
}

void FlappyGame::init() {
    // pinMode(BUZZER_PIN, OUTPUT);
    _birdY    = 28.0f;
    _velY     = 0.0f;
    _score    = 0;
    _started  = false;
    _gameOver = false;
    _lastTick = millis();

    // Space the 2 pipes evenly across the 128px screen
    resetPipe(0, SCREEN_WIDTH + 10);
    resetPipe(1, SCREEN_WIDTH + 10 + (SCREEN_WIDTH + PIPE_W) / 2);
}

void FlappyGame::update(ButtonEvent ev) {
    bool flapPressed = (ev == ButtonEvent::UP || ev == ButtonEvent::SELECT_SHORT);

    // Waiting on "Ready" hover screen until first flap
    if (!_started) {
        if (flapPressed) {
            _started = true;
            _velY = -2.6f;
            beep(900, 35);
        }
        return;
    }

    // Restart immediately on flap after Game Over
    if (_gameOver) {
        if (flapPressed) {
            init();
        }
        return;
    }

    if (flapPressed) {
        _velY = -2.6f;
        beep(900, 35);
    }

    // Fixed ~33 FPS physics step (30ms)
    uint32_t now = millis();
    if (now - _lastTick < 30) return;
    _lastTick = now;

    // Gravity & vertical position
    _velY += 0.24f;
    if (_velY > 3.6f) _velY = 3.6f;
    _birdY += _velY;

    // Ceiling & floor bounds
    if (_birdY < 11.0f) {
        _birdY = 11.0f;
        _velY = 0.0f;
    }
    if (_birdY + BIRD_H >= SCREEN_HEIGHT - 2) {
        _birdY = SCREEN_HEIGHT - 2 - BIRD_H;
        _gameOver = true;
        if (_score > _best) _best = _score;
        beep(220, 220);
        return;
    }

    // Scroll pipes & check collisions (speed scales slightly with score)
    float speed = 1.6f + min(1.2f, _score * 0.05f);
    for (uint8_t i = 0; i < PIPE_COUNT; i++) {
        _pipes[i].x -= speed;

        // Recycle off-screen pipe
        if (_pipes[i].x + PIPE_W < 0) {
            uint8_t other = (i + 1) % PIPE_COUNT;
            resetPipe(i, _pipes[other].x + (SCREEN_WIDTH + PIPE_W) / 2);
        }

        // Award point once pipe center passes bird
        if (!_pipes[i].scored && (_pipes[i].x + PIPE_W < BIRD_X)) {
            _pipes[i].scored = true;
            _score++;
            if (_score > _best) _best = _score;
            beep(1400, 45);
        }

        // AABB collision check (with 1px forgiveness margin so controls feel fair)
        int16_t px = static_cast<int16_t>(_pipes[i].x);
        int16_t by = static_cast<int16_t>(_birdY);
        bool hitX = (BIRD_X + BIRD_W - 1 > px) && (BIRD_X + 1 < px + PIPE_W);
        bool hitTop = (by + 1 < _pipes[i].gapY);
        bool hitBot = (by + BIRD_H - 1 > _pipes[i].gapY + GAP_H);

        if (hitX && (hitTop || hitBot)) {
            _gameOver = true;
            if (_score > _best) _best = _score;
            beep(220, 220);
            return;
        }
    }
}

void FlappyGame::draw(DisplayManager& oled) {
    auto& gfx = oled.canvas();
    gfx.clearDisplay();
    gfx.setTextSize(1);
    gfx.setTextColor(SSD1306_WHITE);

    // Top HUD bar (Score & Best)
    gfx.setCursor(2, 1);
    gfx.printf("SCORE:%u", _score);
    gfx.setCursor(74, 1);
    gfx.printf("BEST:%u", _best);
    gfx.drawLine(0, 10, SCREEN_WIDTH - 1, 10, SSD1306_WHITE);

    // Draw pipes with lip caps
    for (uint8_t i = 0; i < PIPE_COUNT; i++) {
        int16_t px = static_cast<int16_t>(_pipes[i].x);
        int16_t topH = _pipes[i].gapY - 11;
        if (topH > 0) {
            gfx.fillRect(px, 11, PIPE_W, topH, SSD1306_WHITE);
            gfx.drawRect(px - 1, _pipes[i].gapY - 3, PIPE_W + 2, 3, SSD1306_WHITE);
        }

        int16_t botY = _pipes[i].gapY + GAP_H;
        int16_t botH = (SCREEN_HEIGHT - 2) - botY;
        if (botH > 0) {
            gfx.fillRect(px, botY, PIPE_W, botH, SSD1306_WHITE);
            gfx.drawRect(px - 1, botY, PIPE_W + 2, 3, SSD1306_WHITE);
        }
    }

    // Ground line
    gfx.drawLine(0, SCREEN_HEIGHT - 2, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 2, SSD1306_WHITE);

    // Draw bird
    gfx.drawBitmap(BIRD_X, static_cast<int16_t>(_birdY), BIRD_SPRITE, BIRD_W, BIRD_H, SSD1306_WHITE);

    // Overlays for Ready / Game Over
    if (!_started) {
        gfx.fillRoundRect(24, 24, 80, 18, 3, SSD1306_BLACK);
        gfx.drawRoundRect(24, 24, 80, 18, 3, SSD1306_WHITE);
        gfx.setCursor(32, 29);
        gfx.print("PRESS FLAP!");
    } else if (_gameOver) {
        gfx.fillRoundRect(20, 20, 88, 28, 3, SSD1306_BLACK);
        gfx.drawRoundRect(20, 20, 88, 28, 3, SSD1306_WHITE);
        gfx.setCursor(37, 24);
        gfx.print("GAME OVER");
        gfx.setCursor(26, 36);
        gfx.print("Flap / Hold:Exit");
    }

    gfx.display();
}
