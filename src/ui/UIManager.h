#pragma once
#include <Arduino.h>
#include "core/DisplayManager.h"
#include "core/InputManager.h"
#include "media/AnimationEngine.h"
#include "core/SettingsManager.h"
#include "connectivity/OtaUpdater.h"
#include "games/IGame.h"
#include "games/FlappyGame.h"
#include "games/SnakeGame.h"
#include "games/SubwayGame.h"

enum class ScreenState {
    ANIMATION_PLAYER,
    MAIN_MENU,
    SETTINGS,
    GAMES_MENU,
    PLAYING_GAME,
    ABOUT
};

class UIManager {
public:
    UIManager(DisplayManager& oled,
              AnimationEngine& anim,
              SettingsManager& settings,
              OtaUpdater& ota);

    void begin(bool startInMenu = false);
    void update(ButtonEvent ev);

private:
    DisplayManager& _oled;
    AnimationEngine& _anim;
    SettingsManager& _settings;
    OtaUpdater& _ota;

    ScreenState _state = ScreenState::ANIMATION_PLAYER;
    uint8_t _menuCursor = 0;
    uint8_t _settingsCursor = 0;
    uint8_t _gamesCursor = 0;

    // Arcade Games
    FlappyGame _flappyGame;
    SnakeGame _snakeGame;
    SubwayGame _subwayGame;
    IGame* _activeGame = nullptr;

    uint32_t _animStartMs = 0;
    uint32_t _lastCycleMs = 0;
    uint32_t _menuIdleStartMs = 0;
    bool _wifiActive = false;

    void enterAnimationPlayer();
    void enterMainMenu();
    void enterSettings();
    void enterGamesMenu();
    void startGame(IGame* game);
    void enterAbout();
    void runOtaFlow();

    void handleAnimationInput(ButtonEvent ev);
    void handleMainMenuInput(ButtonEvent ev);
    void handleSettingsInput(ButtonEvent ev);
    void handleGamesMenuInput(ButtonEvent ev);
    void handleAboutInput(ButtonEvent ev);

    void drawStatusBar();
    void drawMainMenu();
    void drawSettings();
    void drawGamesMenu();
    void drawAbout();
    void drawOtaStatus(const String& msg, int percent);
};

