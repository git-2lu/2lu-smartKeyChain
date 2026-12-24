#include "games/SnakeGame.h"
#include "config/Config.h"

void SnakeGame::init() {
    _length   = 3;
    _dirX     = 1;
    _dirY     = 0;
    _nextDirX = 1;
    _nextDirY = 0;
    _score    = 0;
    _paused   = false;
    _gameOver = false;
    _lastStep = millis();

    int8_t startX = GRID_W / 2;
    int8_t startY = GRID_H / 2;
    for (uint16_t i = 0; i < _length; i++) {
        _body[i] = { static_cast<int8_t>(startX - i), startY };
    }

    spawnFood();
}

bool SnakeGame::occupies(int8_t x, int8_t y) const {
    for (uint16_t i = 0; i < _length; i++) {
        if (_body[i].x == x && _body[i].y == y) return true;
    }
    return false;
}

void SnakeGame::spawnFood() {
    for (int attempt = 0; attempt < 100; attempt++) {
        int8_t fx = random(0, GRID_W);
        int8_t fy = random(0, GRID_H);
        if (!occupies(fx, fy)) {
            _food = { fx, fy };
            return;
        }
    }
}

void SnakeGame::update(ButtonEvent ev) {
    if (_gameOver) {
        if (ev == ButtonEvent::SELECT_SHORT || ev == ButtonEvent::UP) {
            init();
        }
        return;
    }

    if (ev == ButtonEvent::SELECT_SHORT) {
        _paused = !_paused;
        beep(800, 30);
        return;
    }
    if (_paused) return;

    // Queue next direction (prevent instant 180-degree reversal into self)
    if (ev == ButtonEvent::UP && _dirY == 0) {
        _nextDirX = 0; _nextDirY = -1;
    } else if (ev == ButtonEvent::DOWN && _dirY == 0) {
        _nextDirX = 0; _nextDirY = 1;
    } else if (ev == ButtonEvent::LEFT && _dirX == 0) {
        _nextDirX = -1; _nextDirY = 0;
    } else if (ev == ButtonEvent::RIGHT && _dirX == 0) {
        _nextDirX = 1; _nextDirY = 0;
    }

    // Step interval speeds up as snake grows (150ms -> 65ms)
    uint32_t stepMs = max(65, 150 - static_cast<int>(_score * 4));
    uint32_t now = millis();
    if (now - _lastStep < stepMs) return;
    _lastStep = now;

    _dirX = _nextDirX;
    _dirY = _nextDirY;

    int8_t newX = _body[0].x + _dirX;
    int8_t newY = _body[0].y + _dirY;

    // Wall collision check
    if (newX < 0 || newX >= GRID_W || newY < 0 || newY >= GRID_H) {
        _gameOver = true;
        if (_score > _best) _best = _score;
        beep(220, 220);
        return;
    }

    // Self collision check (ignore tail tip since it moves away unless growing)
    for (uint16_t i = 0; i < _length - 1; i++) {
        if (_body[i].x == newX && _body[i].y == newY) {
            _gameOver = true;
            if (_score > _best) _best = _score;
            beep(220, 220);
            return;
        }
    }

    bool ateFood = (newX == _food.x && newY == _food.y);
    if (ateFood && _length < MAX_LEN) {
        _length++;
    }

    // Shift body segments forward
    for (int i = static_cast<int>(_length) - 1; i > 0; i--) {
        _body[i] = _body[i - 1];
    }
    _body[0] = { newX, newY };

    if (ateFood) {
        _score++;
        if (_score > _best) _best = _score;
        beep(1350, 40);
        spawnFood();
    }
}

void SnakeGame::draw(DisplayManager& oled) {
    auto& gfx = oled.canvas();
    gfx.clearDisplay();
    gfx.setTextSize(1);
    gfx.setTextColor(SSD1306_WHITE);

    // Top HUD bar
    gfx.setCursor(2, 1);
    gfx.printf("SCORE:%u", _score);
    gfx.setCursor(74, 1);
    gfx.printf("BEST:%u", _best);
    gfx.drawRect(0, HUD_HEIGHT - 1, SCREEN_WIDTH, SCREEN_HEIGHT - HUD_HEIGHT + 1, SSD1306_WHITE);

    // Draw blinking food pellet
    int16_t fx = _food.x * CELL_SIZE;
    int16_t fy = HUD_HEIGHT + (_food.y * CELL_SIZE);
    if ((millis() / 200) % 2 == 0) {
        gfx.fillRect(fx + 1, fy + 1, CELL_SIZE - 1, CELL_SIZE - 1, SSD1306_WHITE);
    } else {
        gfx.drawRect(fx, fy, CELL_SIZE, CELL_SIZE, SSD1306_WHITE);
    }

    // Draw snake segments (solid head, slightly inset body blocks for clean separation)
    for (uint16_t i = 0; i < _length; i++) {
        int16_t sx = _body[i].x * CELL_SIZE;
        int16_t sy = HUD_HEIGHT + (_body[i].y * CELL_SIZE);
        if (i == 0) {
            gfx.fillRect(sx, sy, CELL_SIZE, CELL_SIZE, SSD1306_WHITE);
        } else {
            gfx.fillRect(sx, sy, CELL_SIZE - 1, CELL_SIZE - 1, SSD1306_WHITE);
        }
    }

    // Overlays for Pause / Game Over
    if (_paused) {
        gfx.fillRoundRect(34, 26, 60, 16, 3, SSD1306_BLACK);
        gfx.drawRoundRect(34, 26, 60, 16, 3, SSD1306_WHITE);
        gfx.setCursor(46, 30);
        gfx.print("PAUSED");
    } else if (_gameOver) {
        gfx.fillRoundRect(20, 22, 88, 28, 3, SSD1306_BLACK);
        gfx.drawRoundRect(20, 22, 88, 28, 3, SSD1306_WHITE);
        gfx.setCursor(37, 26);
        gfx.print("GAME OVER");
        gfx.setCursor(25, 38);
        gfx.print("Sel:Retry Hold:Ex");
    }

    gfx.display();
}
