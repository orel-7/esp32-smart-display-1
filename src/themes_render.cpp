#include "themes_render.h"
#include "display_driver.h"
#include "app_state.h"
#include "imu_driver.h"

void drawAnimatedCharacter(int16_t cx, int16_t cy, float scale, bool sleepy) {
    const ThemePalette& th = getTheme();
    uint32_t t = millis();
    int speedDiv = (appConfig.animSpeed == 3) ? 180 : (appConfig.animSpeed == 1 ? 500 : 300);
    float bob = sinf((float)t / speedDiv) * 4.0f * scale;
    int16_t y = cy + (int16_t)bob;

    // Eye offset from IMU tilt
    int16_t ex = (int16_t)(imuData.tiltX * 7.0f * scale);
    int16_t ey = (int16_t)(imuData.tiltY * 5.0f * scale);

    // Blink every ~3.5s
    bool blink = ((t % 3500) < 130) || sleepy;

    if (appConfig.theme == THEME_ROBOT) {
        int16_t w = (int16_t)(84 * scale), h = (int16_t)(66 * scale);
        // Antenna
        canvas.drawLine(cx, y - h/2, cx, y - h/2 - (int16_t)(14 * scale), th.accent);
        canvas.fillCircle(cx, y - h/2 - (int16_t)(16 * scale), (int16_t)(4 * scale), th.accent2);
        // Head
        canvas.fillRoundRect(cx - w/2, y - h/2, w, h, (int16_t)(16 * scale), th.surface);
        canvas.drawRoundRect(cx - w/2, y - h/2, w, h, (int16_t)(16 * scale), th.accent);
        // Visor
        canvas.fillRoundRect(cx - w/2 + 8, y - h/2 + 12, w - 16, h - 28, (int16_t)(10 * scale), th.bg);
        // Eyes
        int16_t eyeY = y - (int16_t)(4 * scale) + ey;
        int16_t eyeDist = (int16_t)(18 * scale);
        if (blink) {
            canvas.fillRect(cx - eyeDist - 7 + ex, eyeY, 14, 3, th.accent);
            canvas.fillRect(cx + eyeDist - 7 + ex, eyeY, 14, 3, th.accent);
        } else {
            canvas.fillCircle(cx - eyeDist + ex, eyeY, (int16_t)(7 * scale), th.accent);
            canvas.fillCircle(cx + eyeDist + ex, eyeY, (int16_t)(7 * scale), th.accent);
            canvas.fillCircle(cx - eyeDist + ex - 2, eyeY - 2, (int16_t)(2 * scale), TFT_WHITE);
            canvas.fillCircle(cx + eyeDist + ex - 2, eyeY - 2, (int16_t)(2 * scale), TFT_WHITE);
        }
        // Smile
        canvas.drawRoundRect(cx - 10, y + (int16_t)(16 * scale), 20, 4, 2, th.accent2);
    } else if (appConfig.theme == THEME_SPACESHIP) {
        int16_t r = (int16_t)(34 * scale);
        // Thruster flame
        int16_t flameH = (int16_t)((12 + (t / 60 % 8)) * scale);
        canvas.fillTriangle(cx - 10, y + r - 4, cx + 10, y + r - 4, cx, y + r + flameH, th.accent);
        // Hull
        canvas.fillTriangle(cx, y - r - 10, cx - r, y + r - 4, cx + r, y + r - 4, th.surface);
        canvas.drawTriangle(cx, y - r - 10, cx - r, y + r - 4, cx + r, y + r - 4, th.accent);
        // Cockpit window
        canvas.fillCircle(cx + ex/2, y - 4 + ey/2, (int16_t)(13 * scale), th.accent2);
        canvas.fillCircle(cx + ex/2 - 3, y - 7 + ey/2, (int16_t)(4 * scale), TFT_WHITE);
    } else if (appConfig.theme == THEME_PIXEL_CAT) {
        int16_t w = (int16_t)(76 * scale), h = (int16_t)(60 * scale);
        // Ears
        canvas.fillTriangle(cx - w/2 + 2, y - h/2 + 6, cx - w/2 + 12, y - h/2 - 16, cx - w/2 + 26, y - h/2 + 2, th.accent);
        canvas.fillTriangle(cx + w/2 - 2, y - h/2 + 6, cx + w/2 - 12, y - h/2 - 16, cx + w/2 - 26, y - h/2 + 2, th.accent);
        // Face
        canvas.fillRoundRect(cx - w/2, y - h/2, w, h, (int16_t)(20 * scale), th.surface);
        canvas.drawRoundRect(cx - w/2, y - h/2, w, h, (int16_t)(20 * scale), th.accent);
        // Eyes
        int16_t eyeY = y - (int16_t)(4 * scale) + ey;
        int16_t eyeDist = (int16_t)(16 * scale);
        if (blink) {
            canvas.drawFastHLine(cx - eyeDist - 6 + ex, eyeY, 12, th.accent2);
            canvas.drawFastHLine(cx + eyeDist - 6 + ex, eyeY, 12, th.accent2);
        } else {
            canvas.fillCircle(cx - eyeDist + ex, eyeY, (int16_t)(6 * scale), th.accent2);
            canvas.fillCircle(cx + eyeDist + ex, eyeY, (int16_t)(6 * scale), th.accent2);
        }
        // Nose
        canvas.fillTriangle(cx - 4, y + 6, cx + 4, y + 6, cx, y + 11, th.accent);
    } else {
        // THEME_RETRO_GAME: Arcade Ghost / Pac-buddy
        int16_t r = (int16_t)(30 * scale);
        canvas.fillCircle(cx, y - 4, r, th.accent);
        canvas.fillRect(cx - r, y - 4, r * 2, r, th.accent);
        // Eyes
        canvas.fillCircle(cx - 11 + ex, y - 6 + ey, (int16_t)(7 * scale), TFT_WHITE);
        canvas.fillCircle(cx + 11 + ex, y - 6 + ey, (int16_t)(7 * scale), TFT_WHITE);
        if (!blink) {
            canvas.fillCircle(cx - 11 + ex * 2, y - 6 + ey * 2, (int16_t)(3 * scale), TFT_BLUE);
            canvas.fillCircle(cx + 11 + ex * 2, y - 6 + ey * 2, (int16_t)(3 * scale), TFT_BLUE);
        }
    }

    if (sleepy) {
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(th.muted, th.bg);
        canvas.setFont(&fonts::Font2);
        canvas.drawString("zZz", cx + 38, y - 34);
    }
}
