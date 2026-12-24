#include "ui/UIManager.h"
#include "config/Config.h"
#include "connectivity/WifiManager.h"
#include "core/PowerManager.h"
#include <esp_ota_ops.h>


static constexpr uint32_t AUTO_CYCLE_INTERVAL_MS = 5000;

UIManager::UIManager(DisplayManager& oled,
                     AnimationEngine& anim,
                     SettingsManager& settings,
                     OtaUpdater& ota)
    : _oled(oled), _anim(anim), _settings(settings), _ota(ota) {}

void UIManager::begin(bool startInMenu) {
    auto& cfg = _settings.get();
    _flappyGame.setBest(cfg.flappyBest);
    _snakeGame.setBest(cfg.snakeBest);
    _subwayGame.setBest(cfg.subwayBest);

    _anim.select(_settings.get().defaultGifIndex);
    if (startInMenu) {
        enterMainMenu();
    } else {
        enterAnimationPlayer();
    }
}

void UIManager::enterAnimationPlayer() {
    _state = ScreenState::ANIMATION_PLAYER;
    _animStartMs = millis();
    _lastCycleMs = millis();
    _oled.clear();
}

void UIManager::enterMainMenu() {
    _state = ScreenState::MAIN_MENU;
    _menuCursor = 0;
    _menuIdleStartMs = millis();
    drawMainMenu();
}

void UIManager::enterSettings() {
    _state = ScreenState::SETTINGS;
    _settingsCursor = 0;
    _menuIdleStartMs = millis();
    drawSettings();
}

void UIManager::enterAbout() {
    _state = ScreenState::ABOUT;
    _menuIdleStartMs = millis();
    drawAbout();
}

void UIManager::update(ButtonEvent ev) {
    uint32_t now = millis();

    if (ev != ButtonEvent::NONE) {
        _menuIdleStartMs = now;
    }

    if (_state == ScreenState::ANIMATION_PLAYER) {
        handleAnimationInput(ev);

        // Auto-cycle GIFs every 5s if enabled (skip 1-frame static cards)
        if (_settings.get().autoCycle &&
            !_anim.isStaticCard(_anim.currentIndex()) &&
            (now - _lastCycleMs >= AUTO_CYCLE_INTERVAL_MS)) {
            _lastCycleMs = now;
            _anim.next();
        }

        // Render active GIF frame (Status Bar hidden)
        _anim.update(_oled);

        // Check animation timeout -> Deep Sleep
        uint32_t timeoutMs = static_cast<uint32_t>(_settings.get().animTimeoutSec) * 1000UL;
        if (now - _animStartMs >= timeoutMs) {
            _anim.end();
            PowerManager::enterDeepSleep(_oled);
        }
        return;
    }

     if (_state == ScreenState::PLAYING_GAME && _activeGame != nullptr) {
        if (ev == ButtonEvent::SELECT_LONG) {
            if (_settings.updateHighScore(_gamesCursor, _activeGame->best())) {
                _settings.save();
            }
            enterGamesMenu();
            return;
        }
        if (!_activeGame->isGameOver()) {
            _menuIdleStartMs = now;
        } else if (now - _menuIdleStartMs >= MENU_INACTIVITY_MS) {
            _settings.updateHighScore(_gamesCursor, _activeGame->best());
            _settings.save();
            _anim.end();
            PowerManager::enterDeepSleep(_oled);
        }
        _activeGame->update(ev);
        _activeGame->draw(_oled);
        return;
    }


    // Menu inactivity auto-sleep (30s)
    if (now - _menuIdleStartMs >= MENU_INACTIVITY_MS) {
        _settings.save();
        _anim.end();
        PowerManager::enterDeepSleep(_oled);
    }

    switch (_state) {
        case ScreenState::MAIN_MENU:
            handleMainMenuInput(ev);
            break;
        case ScreenState::SETTINGS:
            handleSettingsInput(ev);
            break;
        case ScreenState::ABOUT:
            handleAboutInput(ev);
            break;
        case ScreenState::GAMES_MENU:
            handleGamesMenuInput(ev);
            break;
        default:
            break;
    }
}

void UIManager::handleAnimationInput(ButtonEvent ev) {
    if (ev == ButtonEvent::LEFT) {
        _anim.prev();
        _animStartMs = millis();
        _lastCycleMs = millis();
    } else if (ev == ButtonEvent::RIGHT) {
        _anim.next();
        _animStartMs = millis();
        _lastCycleMs = millis();
    } else if (ev == ButtonEvent::SELECT_SHORT) {
        // Reset playback timer
        _animStartMs = millis();
    } else if (ev == ButtonEvent::SELECT_LONG) {
        enterMainMenu();
    }
}

void UIManager::handleMainMenuInput(ButtonEvent ev) {
    constexpr uint8_t ITEM_COUNT = 4;

    if (ev == ButtonEvent::UP) {
        _menuCursor = (_menuCursor + ITEM_COUNT - 1) % ITEM_COUNT;
        drawMainMenu();
    } else if (ev == ButtonEvent::DOWN) {
        _menuCursor = (_menuCursor + 1) % ITEM_COUNT;
        drawMainMenu();
    } else if (ev == ButtonEvent::SELECT_SHORT || ev == ButtonEvent::RIGHT) {
        if (_menuCursor == 0) enterSettings();
        else if (_menuCursor == 1) enterGamesMenu(); // Opens Games submenu
        else if (_menuCursor == 2) runOtaFlow();
        else if (_menuCursor == 3) enterAbout();
    } else if (ev == ButtonEvent::SELECT_LONG) {
        enterAnimationPlayer();
    }
}

void UIManager::handleSettingsInput(ButtonEvent ev) {
    constexpr uint8_t ROW_COUNT = 5; // Default, Timeout, Cycle, Brightness, Volume

    if (ev == ButtonEvent::UP) {
        _settingsCursor = (_settingsCursor + ROW_COUNT - 1) % ROW_COUNT;
        drawSettings();
    } else if (ev == ButtonEvent::DOWN) {
        _settingsCursor = (_settingsCursor + 1) % ROW_COUNT;
        drawSettings();
    } else if (ev == ButtonEvent::LEFT || ev == ButtonEvent::RIGHT || ev == ButtonEvent::SELECT_SHORT) {
        int delta = (ev == ButtonEvent::LEFT) ? -1 : 1;

        if (_settingsCursor == 0) {
            _settings.cycleDefaultGif(delta, _anim.count());
            _anim.select(_settings.get().defaultGifIndex);
        } else if (_settingsCursor == 1) {
            _settings.cycleTimeout(delta);
        } else if (_settingsCursor == 2) {
            _settings.toggleAutoCycle();
        } else if (_settingsCursor == 3) {
            _settings.cycleBrightness(delta);
            _oled.setBrightnessLevel(_settings.get().brightness);
        } else if (_settingsCursor == 4) {
            _settings.cycleVolume(delta);
            SoundManager::setVolumeLevel(_settings.get().volume);
            SoundManager::play(1200, 40); // Audio feedback chirp when unmuted!
        }
        drawSettings();
    } else if (ev == ButtonEvent::SELECT_LONG) {
        _settings.save();
        enterMainMenu();
    }
}

void UIManager::handleAboutInput(ButtonEvent ev) {
    if (ev != ButtonEvent::NONE) {
        enterMainMenu();
    }
}

void UIManager::runOtaFlow() {
    _wifiActive = true;
    drawOtaStatus("Connecting WiFi...", -1);

    if (WifiManager::connect(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL)) {
        drawOtaStatus("Checking GitHub...", -1);
        _ota.checkAndUpdate([this](const String& status, int pct) {
            drawOtaStatus(status, pct);
        });
        delay(1500);
        WifiManager::disconnect();
    } else {
        drawOtaStatus("WiFi Failed!", -1);
        delay(1500);
    }

    _wifiActive = false;
    _menuIdleStartMs = millis();
    drawMainMenu();
}

void UIManager::drawStatusBar() {
    auto& gfx = _oled.canvas();
    gfx.setTextSize(1);
    gfx.setTextColor(SSD1306_WHITE);

    // Left: Wi-Fi status
    gfx.setCursor(0, 2);
    gfx.print(_wifiActive ? "WiFi:ON" : "WiFi:OFF");

    // Right: Battery percentage + mini battery outline
    uint8_t bat = PowerManager::getBatteryPercent();
    gfx.setCursor(82, 2);
    gfx.printf("%3d%%", bat);
    gfx.drawRect(108, 2, 16, 8, SSD1306_WHITE);
    gfx.fillRect(124, 4, 2, 4, SSD1306_WHITE);
    int fillW = (12 * bat) / 100;
    if (fillW > 0) {
        gfx.fillRect(110, 4, fillW, 4, SSD1306_WHITE);
    }

    // Divider line
    gfx.drawLine(0, 12, SCREEN_WIDTH - 1, 12, SSD1306_WHITE);
}

void UIManager::drawMainMenu() {
    const char* items[4] = { "Settings", "Games", "Update", "About" };
    auto& gfx = _oled.canvas();
    gfx.clearDisplay();
    drawStatusBar();

    for (uint8_t i = 0; i < 4; i++) {
        int16_t y = 15 + (i * 12);
        if (i == _menuCursor) {
            gfx.fillRect(0, y - 1, SCREEN_WIDTH, 11, SSD1306_WHITE);
            gfx.setTextColor(SSD1306_BLACK);
        } else {
            gfx.setTextColor(SSD1306_WHITE);
        }
        gfx.setCursor(4, y);
        gfx.print(i == _menuCursor ? "> " : "  ");
        gfx.print(items[i]);
    }
    gfx.display();
}

void UIManager::drawSettings() {
    auto& cfg = _settings.get();
    auto& gfx = _oled.canvas();
    gfx.clearDisplay();
    drawStatusBar();

    const char* brightLabels[3] = { "Low", "Med", "High" };
    const char* volLabels[4]    = { "Mute", "Low", "Med", "High" };

    String rows[5] = {
        "Def: " + String(_anim.getName(cfg.defaultGifIndex)),
        "Time: " + String(cfg.animTimeoutSec) + "s",
        "Cycle: " + String(cfg.autoCycle ? "On" : "Off"),
        "Bright: " + String(brightLabels[cfg.brightness % 3]),
        "Vol: " + String(volLabels[cfg.volume % 4])
    };

    for (uint8_t i = 0; i < 5; i++) {
        int16_t y = 14 + (i * 10);
        if (i == _settingsCursor) {
            gfx.fillRect(0, y - 1, SCREEN_WIDTH, 10, SSD1306_WHITE);
            gfx.setTextColor(SSD1306_BLACK);
        } else {
            gfx.setTextColor(SSD1306_WHITE);
        }
        gfx.setCursor(2, y);
        gfx.print(rows[i]);
    }
    gfx.display();
}

void UIManager::drawAbout() {
    const esp_partition_t* running = esp_ota_get_running_partition();
    auto& gfx = _oled.canvas();
    gfx.clearDisplay();
    drawStatusBar();

    gfx.setTextColor(SSD1306_WHITE);
    gfx.setCursor(2, 18);
    gfx.printf("FW Version: v%s", FW_VERSION);

    gfx.setCursor(2, 31);
    gfx.printf("OTA Slot  : %s", running ? running->label : "unknown");

    gfx.setCursor(2, 44);
    gfx.printf("GIF Count : %u", static_cast<unsigned>(_anim.count()));

    gfx.display();
}

void UIManager::drawOtaStatus(const String& msg, int percent) {
    auto& gfx = _oled.canvas();
    gfx.clearDisplay();
    drawStatusBar();

    gfx.setTextColor(SSD1306_WHITE);
    gfx.setCursor(2, 20);
    gfx.println(msg);

    if (percent >= 0) {
        if (percent > 100) percent = 100;
        gfx.drawRect(10, 36, 108, 12, SSD1306_WHITE);
        int fillW = (104 * percent) / 100;
        if (fillW > 0) {
            gfx.fillRect(12, 38, fillW, 8, SSD1306_WHITE);
        }
        gfx.setCursor(54, 52);
        gfx.printf("%d%%", percent);
    }

    gfx.display();
}

void UIManager::enterGamesMenu() {
    _state = ScreenState::GAMES_MENU;
    _gamesCursor = 0;
    _activeGame = nullptr;
    _menuIdleStartMs = millis();
    drawGamesMenu();
}

void UIManager::startGame(IGame* game) {
    if (!game) return;
    _activeGame = game;
    _activeGame->init();
    _state = ScreenState::PLAYING_GAME;
    _menuIdleStartMs = millis();
}

void UIManager::handleGamesMenuInput(ButtonEvent ev) {
    constexpr uint8_t GAME_ITEMS = 3; // No of games

    if (ev == ButtonEvent::UP) {
        _gamesCursor = (_gamesCursor + GAME_ITEMS - 1) % GAME_ITEMS;
        drawGamesMenu();
    } else if (ev == ButtonEvent::DOWN) {
        _gamesCursor = (_gamesCursor + 1) % GAME_ITEMS;
        drawGamesMenu();
    } else if (ev == ButtonEvent::SELECT_SHORT || ev == ButtonEvent::RIGHT) {
        if (_gamesCursor == 0) startGame(&_flappyGame);
        else if (_gamesCursor == 1) startGame(&_snakeGame);
        else if (_gamesCursor == 2) startGame(&_subwayGame);
        else drawGamesMenu();
    } else if (ev == ButtonEvent::SELECT_LONG || ev == ButtonEvent::LEFT) {
        enterMainMenu();
    }
}

void UIManager::drawGamesMenu() {
    const char* items[3] = { "Flappy Bird", "Snake", "Subway Surfer" };
    auto& gfx = _oled.canvas();
    gfx.clearDisplay();
    drawStatusBar();

    for (uint8_t i = 0; i < 3; i++) {
        int16_t y = 18 + (i * 14);
        if (i == _gamesCursor) {
            gfx.fillRect(0, y - 2, SCREEN_WIDTH, 12, SSD1306_WHITE);
            gfx.setTextColor(SSD1306_BLACK);
        } else {
            gfx.setTextColor(SSD1306_WHITE);
        }
        gfx.setCursor(4, y);
        gfx.print(i == _gamesCursor ? "> " : "  ");
        gfx.print(items[i]);
    }
    gfx.display();
}
