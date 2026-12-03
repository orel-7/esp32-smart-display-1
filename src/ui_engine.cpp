#include "ui_engine.h"
#include "display_driver.h"
#include "app_state.h"

TouchEvent pollTouch() {
    TouchEvent ev;
    uint16_t tx = 0, ty = 0;
    bool touched = tft.getTouch(&tx, &ty);

    static bool wasDown = false;
    static int16_t startX = 0, startY = 0;
    static int16_t lastX = 0, lastY = 0;
    static uint32_t downMs = 0;
    static bool longFired = false;

    uint32_t now = millis();
    ev.isDown = touched;
    ev.x = touched ? (int16_t)tx : lastX;
    ev.y = touched ? (int16_t)ty : lastY;

    if (touched) {
        lastInteractionMs = now;
        if (screenAsleep) {
            screenAsleep = false;
            setScreenBrightness(appConfig.brightness);
            wasDown = true;
            startX = tx; startY = ty;
            lastX = tx; lastY = ty;
            downMs = now;
            longFired = true; // consume wake tap
            return ev;
        }
        if (!wasDown) {
            wasDown = true;
            startX = tx; startY = ty;
            lastX = tx; lastY = ty;
            downMs = now;
            longFired = false;
        } else {
            lastX = tx; lastY = ty;
            if (!longFired && (now - downMs > 650) &&
                abs(lastX - startX) < 18 && abs(lastY - startY) < 18) {
                longFired = true;
                ev.gesture = GESTURE_LONG_PRESS;
            }
        }
    } else if (wasDown) {
        wasDown = false;
        if (!longFired) {
            int16_t dx = lastX - startX;
            int16_t dy = lastY - startY;
            if (abs(dx) > 35 && abs(dx) > abs(dy)) {
                ev.gesture = (dx > 0) ? GESTURE_SWIPE_RIGHT : GESTURE_SWIPE_LEFT;
            } else if (abs(dy) > 35 && abs(dy) > abs(dx)) {
                ev.gesture = (dy > 0) ? GESTURE_SWIPE_DOWN : GESTURE_SWIPE_UP;
            } else if (now - downMs < 500) {
                ev.gesture = GESTURE_TAP;
                ev.x = startX;
                ev.y = startY;
            }
        }
    }
    return ev;
}

void drawAppleHeader(const char* title, uint16_t accentColor) {
    const ThemePalette& th = getTheme();
    canvas.setTextDatum(TC_DATUM);
    canvas.setTextColor(th.text, th.bg);
    canvas.setFont(&fonts::efontCN_14);
    canvas.drawString(title, 120, 14);
    canvas.drawFastHLine(70, 32, 100, accentColor);
}

void drawHomeBackHint() {
    const ThemePalette& th = getTheme();
    // Subtle Apple-style home indicator pill at bottom
    canvas.fillRoundRect(95, 224, 50, 5, 2, th.muted);
}

void drawBrightnessOverlay() {
    const ThemePalette& th = getTheme();
    canvas.fillRoundRect(40, 60, 160, 120, 22, th.surface);
    canvas.drawRoundRect(40, 60, 160, 120, 22, th.accent);

    canvas.setTextDatum(TC_DATUM);
    canvas.setTextColor(th.text, th.surface);
    canvas.setFont(&fonts::efontCN_14);
    canvas.drawString("Brightness", 120, 74);

    int pct = map(appConfig.brightness, 20, 255, 5, 100);
    canvas.setFont(&fonts::Font2);
    canvas.drawString(String(pct) + "%", 120, 96);

    // Slider bar
    canvas.fillRoundRect(56, 122, 128, 22, 11, th.bg);
    int fillW = map(appConfig.brightness, 20, 255, 16, 128);
    canvas.fillRoundRect(56, 122, fillW, 22, 11, th.accent);

    canvas.setTextColor(th.muted, th.surface);
    canvas.setFont(&fonts::Font0);
    canvas.drawString("Tap outside to close", 120, 158);
}

bool handleBrightnessOverlayTouch(const TouchEvent& ev) {
    if (!brightnessOverlayOpen) return false;

    if (ev.isDown && ev.y >= 105 && ev.y <= 155 && ev.x >= 45 && ev.x <= 195) {
        int b = map(constrain(ev.x, 56, 184), 56, 184, 20, 255);
        appConfig.brightness = (uint8_t)b;
        setScreenBrightness(appConfig.brightness);
        return true;
    }
    if (ev.gesture == GESTURE_TAP) {
        if (ev.x < 40 || ev.x > 200 || ev.y < 60 || ev.y > 180) {
            brightnessOverlayOpen = false;
            saveConfig();
        }
        return true;
    }
    if (ev.gesture == GESTURE_SWIPE_DOWN) {
        brightnessOverlayOpen = false;
        saveConfig();
        return true;
    }
    return true;
}
