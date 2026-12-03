#include "screens_apps.h"
#include "display_driver.h"
#include "app_state.h"
#include "imu_driver.h"
#include <LittleFS.h>
#include <WiFi.h>

// ============================================================================
// TIMER
// ============================================================================
static uint32_t timerSetSec = 60;
static uint32_t timerRemSec = 60;
static bool timerRunning = false;
static uint32_t timerLastTick = 0;

void renderTimerScreen() {
    const ThemePalette& th = getTheme();
    if (timerRunning && (millis() - timerLastTick >= 1000)) {
        timerLastTick = millis();
        if (timerRemSec > 0) timerRemSec--;
        else timerRunning = false;
    }

    canvas.fillScreen(th.bg);
    drawAppleHeader("Timer", th.accent);

    char buf[16];
    snprintf(buf, sizeof(buf), "%02lu:%02lu", timerRemSec / 60, timerRemSec % 60);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(timerRemSec == 0 ? 0xF800 : th.text, th.bg);
    canvas.setFont(&fonts::Font4);
    canvas.drawString(buf, 120, 88);

    // -1m / +1m buttons
    canvas.fillRoundRect(42, 122, 64, 30, 15, th.surface);
    canvas.fillRoundRect(134, 122, 64, 30, 15, th.surface);
    canvas.setFont(&fonts::Font2);
    canvas.setTextColor(th.text, th.surface);
    canvas.drawString("-1m", 74, 137);
    canvas.drawString("+1m", 166, 137);

    // Start/Pause & Reset
    canvas.fillRoundRect(42, 164, 74, 32, 16, timerRunning ? 0xFD20 : 0x07E0);
    canvas.setTextColor(TFT_BLACK, timerRunning ? 0xFD20 : 0x07E0);
    canvas.drawString(timerRunning ? "Pause" : "Start", 79, 180);

    canvas.fillRoundRect(124, 164, 74, 32, 16, th.surface);
    canvas.setTextColor(th.text, th.surface);
    canvas.drawString("Reset", 161, 180);

    drawHomeBackHint();
}

void handleTimerTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 212)) {
        currentScreen = SCREEN_HOME;
        return;
    }
    if (ev.gesture == GESTURE_TAP) {
        if (ev.y >= 120 && ev.y <= 155) {
            if (ev.x < 120 && timerSetSec > 60) { timerSetSec -= 60; timerRemSec = timerSetSec; timerRunning = false; }
            else if (ev.x >= 120 && timerSetSec < 3600) { timerSetSec += 60; timerRemSec = timerSetSec; timerRunning = false; }
        } else if (ev.y >= 162 && ev.y <= 200) {
            if (ev.x < 120) {
                timerRunning = !timerRunning;
                timerLastTick = millis();
            } else {
                timerRunning = false;
                timerRemSec = timerSetSec;
            }
        }
    }
}

// ============================================================================
// CALCULATOR
// ============================================================================
static double calcAcc = 0, calcCur = 0;
static char calcOp = 0;
static bool calcNewInput = true;
static const char* CALC_KEYS[16] = {
    "7","8","9","/",
    "4","5","6","*",
    "1","2","3","-",
    "C","0","=","+"
};

void renderCalcScreen() {
    const ThemePalette& th = getTheme();
    canvas.fillScreen(th.bg);

    // Display
    canvas.fillRoundRect(46, 20, 148, 32, 10, th.surface);
    canvas.setTextDatum(MR_DATUM);
    canvas.setTextColor(th.text, th.surface);
    canvas.setFont(&fonts::Font2);
    String s = String(calcCur, (calcCur == (long)calcCur) ? 0 : 2);
    if (s.length() > 11) s = s.substring(0, 11);
    canvas.drawString(s, 186, 36);

    for (int i = 0; i < 16; i++) {
        int col = i % 4, row = i / 4;
        int x = 44 + col * 39;
        int y = 58 + row * 38;
        bool isOp = (col == 3 || i == 12 || i == 14);
        uint16_t bg = isOp ? th.accent : th.surface;
        uint16_t fg = isOp ? th.bg : th.text;
        canvas.fillRoundRect(x, y, 34, 32, 8, bg);
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(fg, bg);
        canvas.drawString(CALC_KEYS[i], x + 17, y + 16);
    }
    drawHomeBackHint();
}

void handleCalcTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 214)) {
        currentScreen = SCREEN_HOME;
        return;
    }
    if (ev.gesture != GESTURE_TAP) return;
    for (int i = 0; i < 16; i++) {
        int col = i % 4, row = i / 4;
        int x = 44 + col * 39, y = 58 + row * 38;
        if (ev.x >= x && ev.x <= x + 34 && ev.y >= y && ev.y <= y + 32) {
            const char* k = CALC_KEYS[i];
            if (k[0] >= '0' && k[0] <= '9') {
                int d = k[0] - '0';
                calcCur = calcNewInput ? d : (calcCur * 10 + d);
                calcNewInput = false;
            } else if (k[0] == 'C') {
                calcAcc = 0; calcCur = 0; calcOp = 0; calcNewInput = true;
            } else if (k[0] == '=') {
                if (calcOp == '+') calcCur = calcAcc + calcCur;
                else if (calcOp == '-') calcCur = calcAcc - calcCur;
                else if (calcOp == '*') calcCur = calcAcc * calcCur;
                else if (calcOp == '/' && calcCur != 0) calcCur = calcAcc / calcCur;
                calcOp = 0; calcNewInput = true;
            } else {
                calcAcc = calcCur; calcOp = k[0]; calcNewInput = true;
            }
            return;
        }
    }
}

// ============================================================================
// FOCUS TIMER & STAND-UP REMINDER
// ============================================================================
static bool focusRunning = false;
static uint32_t focusRemSec = 25 * 60;
static uint32_t focusLastTick = 0;

void renderFocusScreen() {
    const ThemePalette& th = getTheme();
    if (focusRunning && (millis() - focusLastTick >= 1000)) {
        focusLastTick = millis();
        if (focusRemSec > 0) focusRemSec--;
        else focusRunning = false;
    }

    canvas.fillScreen(th.bg);
    drawAppleHeader("Focus & Stand", th.accent);

    char buf[16];
    snprintf(buf, sizeof(buf), "%02lu:%02lu", focusRemSec / 60, focusRemSec % 60);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(th.text, th.bg);
    canvas.setFont(&fonts::Font4);
    canvas.drawString(buf, 120, 82);

    // Stand-up reminder status
    uint32_t sitMin = (millis() / 60000) % (appConfig.standReminderMin + 1);
    canvas.setFont(&fonts::Font0);
    if (sitMin >= appConfig.standReminderMin) {
        canvas.setTextColor(0xFD20, th.bg);
        canvas.drawString("Time to stand up & stretch!", 120, 120);
    } else {
        canvas.setTextColor(th.muted, th.bg);
        canvas.drawString("Stand reminder: " + String(appConfig.standReminderMin - sitMin) + "m", 120, 120);
    }

    canvas.fillRoundRect(55, 148, 130, 34, 17, focusRunning ? 0xFD20 : th.accent);
    canvas.setFont(&fonts::Font2);
    canvas.setTextColor(th.bg, focusRunning ? 0xFD20 : th.accent);
    canvas.drawString(focusRunning ? "Pause Focus" : "Start Focus", 120, 165);

    drawHomeBackHint();
}

void handleFocusTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 212)) {
        currentScreen = SCREEN_HOME;
        return;
    }
    if (ev.gesture == GESTURE_TAP && ev.y >= 145 && ev.y <= 185) {
        focusRunning = !focusRunning;
        focusLastTick = millis();
    }
}

// ============================================================================
// STEP COUNTER (Estimated from QMI8658)
// ============================================================================
void renderStepsScreen() {
    const ThemePalette& th = getTheme();
    canvas.fillScreen(th.bg);
    drawAppleHeader("Steps (Est.)", th.accent);

    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(th.accent, th.bg);
    canvas.setFont(&fonts::Font4);
    canvas.drawString(String(imuData.estimatedSteps), 120, 96);

    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(th.muted, th.bg);
    canvas.drawString("Estimated via QMI8658 IMU", 120, 128);
    canvas.drawString("Not a medical measurement", 120, 142);

    canvas.fillRoundRect(70, 166, 100, 30, 15, th.surface);
    canvas.setFont(&fonts::Font2);
    canvas.setTextColor(th.text, th.surface);
    canvas.drawString("Reset", 120, 181);
    drawHomeBackHint();
}

void handleStepsTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 212)) {
        currentScreen = SCREEN_HOME;
    } else if (ev.gesture == GESTURE_TAP && ev.y >= 160 && ev.y <= 200) {
        resetStepCounter();
    }
}

// ============================================================================
// SETTINGS
// ============================================================================
void renderSettingsScreen() {
    const ThemePalette& th = getTheme();
    canvas.fillScreen(th.bg);
    drawAppleHeader("Settings", th.accent);

    canvas.setTextDatum(MC_DATUM);
    canvas.setFont(&fonts::Font2);

    // 4 clean pill rows
    canvas.fillRoundRect(36, 46, 168, 32, 12, th.surface);
    canvas.setTextColor(th.text, th.surface);
    canvas.drawString("Theme: " + String(th.name), 120, 62);

    canvas.fillRoundRect(36, 84, 168, 32, 12, th.surface);
    canvas.drawString("Anim Speed: " + String(appConfig.animSpeed == 1 ? "Slow" : (appConfig.animSpeed == 3 ? "Fast" : "Norm")), 120, 100);

    canvas.fillRoundRect(36, 122, 168, 32, 12, th.surface);
    canvas.drawString("Timeout: " + (appConfig.screenTimeoutSec == 0 ? String("Never") : String(appConfig.screenTimeoutSec) + "s"), 120, 138);

    canvas.fillRoundRect(36, 160, 168, 32, 12, th.surface);
    canvas.drawString(appConfig.powerSave ? "Power Save: ON" : "Power Save: OFF", 120, 176);

    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(th.muted, th.bg);
    canvas.drawString("Swipe Up: Brightness | Long: Reset", 120, 204);
    drawHomeBackHint();
}

void handleSettingsTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 212)) {
        currentScreen = SCREEN_HOME;
        return;
    }
    if (ev.gesture == GESTURE_SWIPE_UP) {
        brightnessOverlayOpen = true;
        return;
    }
    if (ev.gesture == GESTURE_LONG_PRESS) {
        resetConfigDefaults();
        setScreenBrightness(appConfig.brightness);
        return;
    }
    if (ev.gesture == GESTURE_TAP) {
        if (ev.y >= 46 && ev.y <= 78) {
            appConfig.theme = (ThemeID)((appConfig.theme + 1) % THEME_COUNT);
        } else if (ev.y >= 84 && ev.y <= 116) {
            appConfig.animSpeed = (appConfig.animSpeed % 3) + 1;
        } else if (ev.y >= 122 && ev.y <= 154) {
            if (appConfig.screenTimeoutSec == 15) appConfig.screenTimeoutSec = 30;
            else if (appConfig.screenTimeoutSec == 30) appConfig.screenTimeoutSec = 60;
            else if (appConfig.screenTimeoutSec == 60) appConfig.screenTimeoutSec = 0;
            else appConfig.screenTimeoutSec = 15;
        } else if (ev.y >= 160 && ev.y <= 192) {
            appConfig.powerSave = !appConfig.powerSave;
            if (appConfig.powerSave && appConfig.brightness > 100) {
                appConfig.brightness = 90;
                setScreenBrightness(appConfig.brightness);
            }
        }
        saveConfig();
    }
}

// ============================================================================
// ABOUT
// ============================================================================
void renderAboutScreen() {
    const ThemePalette& th = getTheme();
    canvas.fillScreen(th.bg);
    drawAppleHeader("About", th.accent);

    canvas.setTextDatum(MC_DATUM);
    canvas.setFont(&fonts::Font0);
    canvas.setTextColor(th.text, th.bg);
    canvas.drawString(BOARD_NAME, 120, 56);
    canvas.setTextColor(th.muted, th.bg);
    canvas.drawString("LCD: " DISPLAY_CONTROLLER " 240x240", 120, 76);
    canvas.drawString("Touch: " TOUCH_CONTROLLER " | IMU: " IMU_SENSOR, 120, 92);

    size_t totalB = LittleFS.totalBytes();
    size_t usedB  = LittleFS.usedBytes();
    canvas.drawString("Storage: " + String(usedB / 1024) + " / " + String(totalB / 1024) + " KB", 120, 114);
    canvas.drawString("PSRAM: " + String(ESP.getPsramSize() / 1024) + " KB", 120, 130);

    if (WiFi.status() == WL_CONNECTED) {
        canvas.setTextColor(0x07E0, th.bg);
        canvas.drawString("IP: " + WiFi.localIP().toString(), 120, 154);
    } else {
        canvas.setTextColor(th.accent, th.bg);
        canvas.drawString("AP: " WIFI_AP_SSID, 120, 154);
        canvas.drawString("http://192.168.4.1", 120, 170);
    }
    drawHomeBackHint();
}

void handleAboutTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 210)) {
        currentScreen = SCREEN_HOME;
    }
}
