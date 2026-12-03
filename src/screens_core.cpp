#include "screens_core.h"
#include "display_driver.h"
#include "app_state.h"
#include "themes_render.h"
#include "media_player.h"
#include "imu_driver.h"
#include <WiFi.h>
#include <qrcode.h>
#include <time.h>

// ============================================================================
// HOME SCREEN
// ============================================================================
void renderHomeScreen() {
    const ThemePalette& th = getTheme();
    canvas.fillScreen(th.bg);

    bool sleepy = (millis() - imuData.lastMotionMs > 12000);
    if (!renderCurrentMediaFrame()) {
        drawAnimatedCharacter(120, 110, 1.15f, sleepy);
    }

    // Subtle Apple-style bottom Menu pill
    canvas.fillRoundRect(76, 198, 88, 28, 14, th.surface);
    canvas.drawRoundRect(76, 198, 88, 28, 14, th.accent);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(th.text, th.surface);
    canvas.setFont(&fonts::Font2);
    canvas.drawString("MENU", 120, 212);
}

void handleHomeTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_LEFT) {
        nextMediaItem();
    } else if (ev.gesture == GESTURE_SWIPE_RIGHT) {
        prevMediaItem();
    } else if (ev.gesture == GESTURE_SWIPE_UP) {
        brightnessOverlayOpen = true;
    } else if (ev.gesture == GESTURE_TAP) {
        if (ev.y >= 185) {
            currentScreen = SCREEN_MENU;
        } else {
            // Tap center also opens menu if no media, or cycles
            currentScreen = SCREEN_MENU;
        }
    }
}

// ============================================================================
// MENU SCREEN (3x3 Apple-style circular icon grid)
// ============================================================================
struct MenuEntry {
    const char* label;
    ScreenID target;
    uint16_t color;
};

static const MenuEntry MENU_ITEMS[9] = {
    { "Now",      SCREEN_NOW,        0x07FF },
    { "Card",     SCREEN_BIZCARD,    0xFD20 },
    { "Games",    SCREEN_GAMES_MENU, 0xF8B2 },
    { "Timer",    SCREEN_TIMER,      0x07E0 },
    { "Calc",     SCREEN_CALC,       0xFFE0 },
    { "Focus",    SCREEN_FOCUS,      0x781F },
    { "Steps",    SCREEN_STEPS,      0x051D },
    { "Settings", SCREEN_SETTINGS,   0x9CD3 },
    { "About",    SCREEN_ABOUT,      0xFFFF }
};

void renderMenuScreen() {
    const ThemePalette& th = getTheme();
    canvas.fillScreen(th.bg);
    drawAppleHeader("Apps", th.accent);

    for (int i = 0; i < 9; i++) {
        int col = i % 3;
        int row = i / 3;
        int cx = 56 + col * 64;
        int cy = 66 + row * 56;

        canvas.fillCircle(cx, cy, 22, th.surface);
        canvas.drawCircle(cx, cy, 22, MENU_ITEMS[i].color);

        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(MENU_ITEMS[i].color, th.surface);
        canvas.setFont(&fonts::Font2);
        // Short 1-2 char glyph
        char glyph[3] = { MENU_ITEMS[i].label[0], '\0', '\0' };
        canvas.drawString(glyph, cx, cy - 2);

        canvas.setTextColor(th.text, th.bg);
        canvas.setFont(&fonts::Font0);
        canvas.drawString(MENU_ITEMS[i].label, cx, cy + 28);
    }
    drawHomeBackHint();
}

void handleMenuTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 215)) {
        currentScreen = SCREEN_HOME;
        return;
    }
    if (ev.gesture == GESTURE_SWIPE_UP) {
        brightnessOverlayOpen = true;
        return;
    }
    if (ev.gesture == GESTURE_TAP) {
        for (int i = 0; i < 9; i++) {
            int col = i % 3;
            int row = i / 3;
            int cx = 56 + col * 64;
            int cy = 66 + row * 56;
            if (abs(ev.x - cx) < 28 && abs(ev.y - cy) < 28) {
                currentScreen = MENU_ITEMS[i].target;
                return;
            }
        }
    }
}

// ============================================================================
// NOW SCREEN (Clock, Date, Wi-Fi status, Mini Character)
// ============================================================================
void renderNowScreen() {
    const ThemePalette& th = getTheme();
    canvas.fillScreen(th.bg);

    struct tm timeinfo;
    bool hasTime = getLocalTime(&timeinfo, 5);

    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(th.text, th.bg);
    canvas.setFont(&fonts::Font4);
    if (hasTime) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
        canvas.drawString(buf, 120, 48);
        canvas.setFont(&fonts::Font2);
        canvas.setTextColor(th.muted, th.bg);
        snprintf(buf, sizeof(buf), "%02d/%02d/%04d", timeinfo.tm_mday, timeinfo.tm_mon + 1, timeinfo.tm_year + 1900);
        canvas.drawString(buf, 120, 74);
    } else {
        uint32_t s = millis() / 1000;
        char buf[16];
        snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", (s/3600)%24, (s/60)%60, s%60);
        canvas.drawString(buf, 120, 48);
        canvas.setFont(&fonts::Font0);
        canvas.setTextColor(th.muted, th.bg);
        canvas.drawString("Connect Wi-Fi for NTP sync", 120, 72);
    }

    drawAnimatedCharacter(120, 126, 0.7f, false);

    // Wi-Fi status pill
    canvas.setFont(&fonts::Font0);
    if (WiFi.status() == WL_CONNECTED) {
        canvas.setTextColor(0x07E0, th.bg);
        canvas.drawString("WiFi: " + WiFi.localIP().toString(), 120, 192);
    } else {
        canvas.setTextColor(th.accent, th.bg);
        canvas.drawString("AP: SmartPin-Setup (192.168.4.1)", 120, 192);
    }
    drawHomeBackHint();
}

void handleNowTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 210)) {
        currentScreen = SCREEN_HOME;
    }
}

// ============================================================================
// BUSINESS CARD SCREEN (Profiles + Scannable QR Code)
// ============================================================================
static bool bizShowQR = false;

void renderBizCardScreen() {
    const ThemePalette& th = getTheme();
    const BizProfile& p = bizProfiles[appConfig.activeBizProfile % 3];

    if (bizShowQR) {
        // High-contrast white background for reliable QR scanning on 240x240
        canvas.fillScreen(TFT_WHITE);
        QRCode qrcode;
        uint8_t qrcodeData[qrcode_getBufferSize(3)];
        qrcode_initText(&qrcode, qrcodeData, 3, ECC_LOW, p.url.c_str());

        int scale = 4;
        int qrSize = qrcode.size * scale;
        int offX = (240 - qrSize) / 2;
        int offY = (240 - qrSize) / 2 - 8;

        for (uint8_t y = 0; y < qrcode.size; y++) {
            for (uint8_t x = 0; x < qrcode.size; x++) {
                if (qrcode_getModule(&qrcode, x, y)) {
                    canvas.fillRect(offX + x * scale, offY + y * scale, scale, scale, TFT_BLACK);
                }
            }
        }
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(TFT_BLACK, TFT_WHITE);
        canvas.setFont(&fonts::Font0);
        canvas.drawString("Tap to flip | Swipe L/R profile", 120, 214);
        return;
    }

    canvas.fillScreen(th.bg);
    // Profile badge
    canvas.fillRoundRect(75, 22, 90, 22, 11, th.surface);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(th.accent, th.surface);
    canvas.setFont(&fonts::Font2);
    canvas.drawString(p.label, 120, 33);

    drawAnimatedCharacter(120, 88, 0.65f, false);

    canvas.setTextColor(th.text, th.bg);
    canvas.setFont(&fonts::Font4);
    canvas.drawString(p.name, 120, 146);

    canvas.setTextColor(th.muted, th.bg);
    canvas.setFont(&fonts::Font2);
    canvas.drawString(p.tagline, 120, 172);

    canvas.fillRoundRect(70, 192, 100, 24, 12, th.accent);
    canvas.setTextColor(th.bg, th.accent);
    canvas.drawString("Show QR", 120, 204);
}

void handleBizCardTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN) {
        bizShowQR = false;
        currentScreen = SCREEN_HOME;
    } else if (ev.gesture == GESTURE_SWIPE_LEFT) {
        appConfig.activeBizProfile = (appConfig.activeBizProfile + 1) % 3;
        saveConfig();
    } else if (ev.gesture == GESTURE_SWIPE_RIGHT) {
        appConfig.activeBizProfile = (appConfig.activeBizProfile + 2) % 3;
        saveConfig();
    } else if (ev.gesture == GESTURE_TAP) {
        if (ev.y > 220 && !bizShowQR) {
            currentScreen = SCREEN_HOME;
        } else {
            bizShowQR = !bizShowQR;
        }
    }
}
