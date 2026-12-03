#include <Arduino.h>
#include "board_config.h"
#include "display_driver.h"
#include "imu_driver.h"
#include "app_state.h"
#include "ui_engine.h"
#include "media_player.h"
#include "web_portal.h"
#include "screens_core.h"
#include "screens_apps.h"
#include "screens_games.h"

void setup() {
    Serial.begin(115200);
    initAppState();
    initDisplay();
    setScreenBrightness(appConfig.brightness);
    initIMU();
    initMediaPlayer();
    initWiFiAndWeb();
}

void loop() {
    updateIMU();
    handleWiFiLoop();

    TouchEvent ev = pollTouch();

    // Screen sleep timeout
    if (appConfig.screenTimeoutSec > 0 && !screenAsleep) {
        if (millis() - lastInteractionMs > (uint32_t)appConfig.screenTimeoutSec * 1000UL) {
            screenAsleep = true;
            setScreenBrightness(0);
        }
    }

    if (screenAsleep) {
        delay(30);
        return;
    }

    if (brightnessOverlayOpen) {
        handleBrightnessOverlayTouch(ev);
    } else {
        switch (currentScreen) {
            case SCREEN_HOME:          handleHomeTouch(ev); break;
            case SCREEN_MENU:          handleMenuTouch(ev); break;
            case SCREEN_NOW:           handleNowTouch(ev); break;
            case SCREEN_BIZCARD:       handleBizCardTouch(ev); break;
            case SCREEN_TIMER:         handleTimerTouch(ev); break;
            case SCREEN_CALC:          handleCalcTouch(ev); break;
            case SCREEN_FOCUS:         handleFocusTouch(ev); break;
            case SCREEN_STEPS:         handleStepsTouch(ev); break;
            case SCREEN_SETTINGS:      handleSettingsTouch(ev); break;
            case SCREEN_ABOUT:         handleAboutTouch(ev); break;
            case SCREEN_GAMES_MENU:    handleGamesMenuTouch(ev); break;
            case SCREEN_GAME_RAYCAST:  handleRaycastTouch(ev); break;
            case SCREEN_GAME_REACTION: handleReactionTouch(ev); break;
            case SCREEN_GAME_SNAKE:    handleSnakeTouch(ev); break;
            case SCREEN_GAME_MAZE:     handleMazeTouch(ev); break;
            case SCREEN_GAME_SPACE:    handleSpaceTouch(ev); break;
            case SCREEN_GAME_SECRET:   handleSecretTouch(ev); break;
            default:                   currentScreen = SCREEN_HOME; break;
        }
    }

    switch (currentScreen) {
        case SCREEN_HOME:          renderHomeScreen(); break;
        case SCREEN_MENU:          renderMenuScreen(); break;
        case SCREEN_NOW:           renderNowScreen(); break;
        case SCREEN_BIZCARD:       renderBizCardScreen(); break;
        case SCREEN_TIMER:         renderTimerScreen(); break;
        case SCREEN_CALC:          renderCalcScreen(); break;
        case SCREEN_FOCUS:         renderFocusScreen(); break;
        case SCREEN_STEPS:         renderStepsScreen(); break;
        case SCREEN_SETTINGS:      renderSettingsScreen(); break;
        case SCREEN_ABOUT:         renderAboutScreen(); break;
        case SCREEN_GAMES_MENU:    renderGamesMenuScreen(); break;
        case SCREEN_GAME_RAYCAST:  renderRaycastGame(); break;
        case SCREEN_GAME_REACTION: renderReactionGame(); break;
        case SCREEN_GAME_SNAKE:    renderSnakeGame(); break;
        case SCREEN_GAME_MAZE:     renderMazeGame(); break;
        case SCREEN_GAME_SPACE:    renderSpaceGame(); break;
        case SCREEN_GAME_SECRET:   renderSecretGame(); break;
        default:                   renderHomeScreen(); break;
    }

    if (brightnessOverlayOpen) {
        drawBrightnessOverlay();
    }

    pushCanvas();
    delay(16); // ~60fps cap
}
