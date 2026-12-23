#pragma once
#include <Arduino.h>
#include "DisplayManager.h"
#include "InputManager.h"
#include "AnimationEngine.h"
#include "SettingsManager.h"
#include "OtaUpdater.h"

enum class ScreenState {
    ANIMATION_PLAYER,
    MAIN_MENU,
    ANIM_SETTINGS,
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

    uint32_t _animStartMs = 0;
    uint32_t _lastCycleMs = 0;
    uint32_t _menuIdleStartMs = 0;
    bool _wifiActive = false;

    void enterAnimationPlayer();
    void enterMainMenu();
    void enterAnimSettings();
    void enterAbout();
    void runOtaFlow();

    void handleAnimationInput(ButtonEvent ev);
    void handleMainMenuInput(ButtonEvent ev);
    void handleAnimSettingsInput(ButtonEvent ev);
    void handleAboutInput(ButtonEvent ev);

    void drawStatusBar();
    void drawMainMenu();
    void drawAnimSettings();
    void drawAbout();
    void drawOtaStatus(const String& msg, int percent);
};
