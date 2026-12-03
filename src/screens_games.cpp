#include "screens_games.h"
#include "display_driver.h"
#include "app_state.h"
#include "imu_driver.h"
#include <math.h>

// ============================================================================
// GAMES MENU (+ Secret Game unlock via 3x tap on header)
// ============================================================================
static uint8_t secretTapCount = 0;

void renderGamesMenuScreen() {
    const ThemePalette& th = getTheme();
    canvas.fillScreen(th.bg);
    drawAppleHeader("Games", th.accent);

    const char* names[5] = { "3D Raycast FPS", "Reaction Test", "Snake", "Tilt Maze", "Space Shooter" };
    for (int i = 0; i < 5; i++) {
        int y = 44 + i * 33;
        canvas.fillRoundRect(38, y, 164, 28, 12, th.surface);
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(th.text, th.surface);
        canvas.setFont(&fonts::Font2);
        canvas.drawString(names[i], 120, y + 14);
    }
    drawHomeBackHint();
}

void handleGamesMenuTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 212)) {
        secretTapCount = 0;
        currentScreen = SCREEN_HOME;
        return;
    }
    if (ev.gesture == GESTURE_TAP) {
        if (ev.y < 38) {
            secretTapCount++;
            if (secretTapCount >= 3) {
                secretTapCount = 0;
                currentScreen = SCREEN_GAME_SECRET;
            }
            return;
        }
        int idx = (ev.y - 44) / 33;
        if (idx == 0) currentScreen = SCREEN_GAME_RAYCAST;
        else if (idx == 1) currentScreen = SCREEN_GAME_REACTION;
        else if (idx == 2) currentScreen = SCREEN_GAME_SNAKE;
        else if (idx == 3) currentScreen = SCREEN_GAME_MAZE;
        else if (idx == 4) currentScreen = SCREEN_GAME_SPACE;
    }
}

// ============================================================================
// 1. 3D RAYCASTING FPS (Wolfenstein-style, not real Doom)
// ============================================================================
static const uint8_t MAP_W = 8, MAP_H = 8;
static const uint8_t RC_MAP[MAP_H][MAP_W] = {
    {1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,1},
    {1,0,1,0,0,1,0,1},
    {1,0,1,0,0,0,0,1},
    {1,0,0,0,1,1,0,1},
    {1,0,0,0,0,0,0,1},
    {1,0,1,0,0,0,0,1},
    {1,1,1,1,1,1,1,1}
};
static float rcX = 3.5f, rcY = 3.5f, rcAngle = 0.0f;
static float enemyX = 5.5f, enemyY = 5.5f;
static int rcScore = 0;
static uint32_t muzzleMs = 0;

void renderRaycastGame() {
    // Ceiling & floor
    canvas.fillRect(0, 0, 240, 120, 0x1082);
    canvas.fillRect(0, 120, 240, 120, 0x2945);

    const int cols = 60;
    const int colW = 240 / cols;
    const float fov = 1.05f;

    float zBuf[60];
    for (int i = 0; i < cols; i++) {
        float rayA = rcAngle - fov / 2.0f + (fov * i) / cols;
        float dx = cosf(rayA) * 0.08f;
        float dy = sinf(rayA) * 0.08f;
        float rx = rcX, ry = rcY;
        float dist = 0.0f;
        while (dist < 10.0f) {
            rx += dx; ry += dy; dist += 0.08f;
            int mx = (int)rx, my = (int)ry;
            if (mx < 0 || mx >= MAP_W || my < 0 || my >= MAP_H || RC_MAP[my][mx] > 0) break;
        }
        float corrDist = dist * cosf(rayA - rcAngle);
        if (corrDist < 0.2f) corrDist = 0.2f;
        zBuf[i] = corrDist;
        int wallH = (int)(160.0f / corrDist);
        if (wallH > 220) wallH = 220;
        uint8_t shade = (uint8_t)constrain((int)(220 - corrDist * 24), 40, 220);
        uint16_t col = canvas.color565(shade / 2, shade, shade);
        canvas.fillRect(i * colW, 120 - wallH / 2, colW, wallH, col);
    }

    // Simple enemy sprite
    float edx = enemyX - rcX, edy = enemyY - rcY;
    float eDist = sqrtf(edx * edx + edy * edy);
    float eAng = atan2f(edy, edx) - rcAngle;
    while (eAng > PI) eAng -= 2 * PI;
    while (eAng < -PI) eAng += 2 * PI;
    if (fabsf(eAng) < fov / 2.0f && eDist > 0.4f) {
        int sx = (int)((eAng / fov + 0.5f) * 240);
        int sr = (int)(50.0f / eDist);
        int colIdx = constrain(sx / colW, 0, cols - 1);
        if (eDist < zBuf[colIdx]) {
            canvas.fillCircle(sx, 120, sr, 0xF800);
            canvas.fillCircle(sx - sr/3, 120 - sr/4, max(2, sr/5), TFT_YELLOW);
            canvas.fillCircle(sx + sr/3, 120 - sr/4, max(2, sr/5), TFT_YELLOW);
        }
    }

    // Crosshair & muzzle flash
    canvas.drawCircle(120, 120, 8, TFT_GREEN);
    if (millis() - muzzleMs < 100) {
        canvas.fillCircle(120, 190, 18, TFT_YELLOW);
    }

    canvas.setTextDatum(TC_DATUM);
    canvas.setTextColor(TFT_WHITE, 0x1082);
    canvas.setFont(&fonts::Font2);
    canvas.drawString("Score: " + String(rcScore), 120, 12);
    canvas.setFont(&fonts::Font0);
    canvas.drawString("L/R:Turn  Tap:Shoot  Down:Exit", 120, 218);
}

void handleRaycastTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN) {
        currentScreen = SCREEN_GAMES_MENU;
        return;
    }
    if (ev.isDown) {
        if (ev.x < 80) rcAngle -= 0.12f;
        else if (ev.x > 160) rcAngle += 0.12f;
        else if (ev.y < 90) {
            float nx = rcX + cosf(rcAngle) * 0.15f;
            float ny = rcY + sinf(rcAngle) * 0.15f;
            if (RC_MAP[(int)ny][(int)nx] == 0) { rcX = nx; rcY = ny; }
        }
    }
    if (ev.gesture == GESTURE_TAP && ev.x >= 80 && ev.x <= 160 && ev.y >= 90) {
        muzzleMs = millis();
        float edx = enemyX - rcX, edy = enemyY - rcY;
        float eAng = atan2f(edy, edx) - rcAngle;
        while (eAng > PI) eAng -= 2 * PI;
        while (eAng < -PI) eAng += 2 * PI;
        if (fabsf(eAng) < 0.25f) {
            rcScore++;
            enemyX = 1.5f + random(5);
            enemyY = 1.5f + random(5);
        }
    }
}

// ============================================================================
// 2. REACTION TEST
// ============================================================================
static uint8_t reactState = 0; // 0=idle, 1=wait, 2=go, 3=result
static uint32_t reactTargetMs = 0, reactResultMs = 0;

void renderReactionGame() {
    if (reactState == 1 && millis() >= reactTargetMs) {
        reactState = 2;
        reactTargetMs = millis();
    }
    uint16_t bg = (reactState == 2) ? 0x07E0 : (reactState == 1 ? 0xF800 : getTheme().bg);
    canvas.fillScreen(bg);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(reactState == 2 ? TFT_BLACK : TFT_WHITE, bg);
    canvas.setFont(&fonts::Font4);

    if (reactState == 0) {
        canvas.drawString("Reaction", 120, 95);
        canvas.setFont(&fonts::Font2);
        canvas.drawString("Tap to Start", 120, 135);
    } else if (reactState == 1) {
        canvas.drawString("WAIT...", 120, 120);
    } else if (reactState == 2) {
        canvas.drawString("TAP NOW!", 120, 120);
    } else {
        canvas.drawString(String(reactResultMs) + " ms", 120, 105);
        canvas.setFont(&fonts::Font2);
        canvas.drawString("Tap to Retry", 120, 145);
    }
    drawHomeBackHint();
}

void handleReactionTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN) {
        reactState = 0;
        currentScreen = SCREEN_GAMES_MENU;
        return;
    }
    if (ev.gesture == GESTURE_TAP) {
        if (reactState == 0 || reactState == 3) {
            reactState = 1;
            reactTargetMs = millis() + 1200 + random(2500);
        } else if (reactState == 2) {
            reactResultMs = millis() - reactTargetMs;
            reactState = 3;
        }
    }
}

// ============================================================================
// 3. SNAKE
// ============================================================================
static int8_t snX[40] = {10, 9, 8}, snY[40] = {10, 10, 10};
static int snLen = 3, snDx = 1, snDy = 0, foodX = 14, foodY = 10;
static uint32_t snLastMs = 0;

void renderSnakeGame() {
    const ThemePalette& th = getTheme();
    if (millis() - snLastMs > 180) {
        snLastMs = millis();
        for (int i = snLen - 1; i > 0; i--) { snX[i] = snX[i-1]; snY[i] = snY[i-1]; }
        snX[0] += snDx; snY[0] += snDy;
        if (snX[0] < 3 || snX[0] > 20 || snY[0] < 3 || snY[0] > 20) {
            snLen = 3; snX[0] = 10; snY[0] = 10; snDx = 1; snDy = 0;
        }
        if (snX[0] == foodX && snY[0] == foodY) {
            if (snLen < 38) snLen++;
            foodX = 4 + random(15); foodY = 4 + random(15);
        }
    }
    canvas.fillScreen(th.bg);
    canvas.drawCircle(120, 120, 96, th.surface);
    canvas.fillRect(foodX * 10, foodY * 10, 8, 8, 0xF800);
    for (int i = 0; i < snLen; i++) {
        canvas.fillRoundRect(snX[i] * 10, snY[i] * 10, 9, 9, 2, i == 0 ? th.accent : 0x07E0);
    }
    drawHomeBackHint();
}

void handleSnakeTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN && ev.y > 180) {
        currentScreen = SCREEN_GAMES_MENU;
        return;
    }
    if (ev.gesture == GESTURE_SWIPE_LEFT && snDx == 0) { snDx = -1; snDy = 0; }
    else if (ev.gesture == GESTURE_SWIPE_RIGHT && snDx == 0) { snDx = 1; snDy = 0; }
    else if (ev.gesture == GESTURE_SWIPE_UP && snDy == 0) { snDx = 0; snDy = -1; }
    else if (ev.gesture == GESTURE_SWIPE_DOWN && snDy == 0) { snDx = 0; snDy = 1; }
}

// ============================================================================
// 4. TILT MAZE
// ============================================================================
static float mzX = 60, mzY = 60;
static float goalX = 175, goalY = 170;

void renderMazeGame() {
    const ThemePalette& th = getTheme();
    mzX = constrain(mzX + imuData.tiltX * 4.5f, 36.0f, 204.0f);
    mzY = constrain(mzY + imuData.tiltY * 4.5f, 36.0f, 204.0f);

    if (hypot(mzX - goalX, mzY - goalY) < 14) {
        goalX = 50 + random(140);
        goalY = 50 + random(140);
    }

    canvas.fillScreen(th.bg);
    drawAppleHeader("Tilt Maze", th.accent);
    canvas.drawCircle(120, 120, 95, th.surface);
    canvas.fillCircle((int)goalX, (int)goalY, 9, 0x07E0);
    canvas.fillCircle((int)mzX, (int)mzY, 7, th.accent);
    drawHomeBackHint();
}

void handleMazeTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 212)) {
        currentScreen = SCREEN_GAMES_MENU;
    }
}

// ============================================================================
// 5. SPACE SHOOTER
// ============================================================================
static float spX = 120;
static float bulY = -10, bulX = 120;
static float astX = 120, astY = 30;
static int spScore = 0;

void renderSpaceGame() {
    const ThemePalette& th = getTheme();
    spX = constrain(spX + imuData.tiltX * 5.0f, 45.0f, 195.0f);

    if (bulY < 0) { bulY = 185; bulX = spX; }
    else bulY -= 9;

    astY += 2.5f;
    if (astY > 210) { astY = 25; astX = 50 + random(140); }
    if (hypot(bulX - astX, bulY - astY) < 16) {
        spScore++;
        astY = 25; astX = 50 + random(140);
        bulY = -10;
    }

    canvas.fillScreen(0x0003);
    canvas.fillCircle((int)astX, (int)astY, 10, 0xFD20);
    canvas.fillRect((int)bulX - 2, (int)bulY, 4, 10, 0x07FF);
    canvas.fillTriangle((int)spX, 185, (int)spX - 12, 205, (int)spX + 12, 205, th.accent);

    canvas.setTextDatum(TC_DATUM);
    canvas.setTextColor(TFT_WHITE, 0x0003);
    canvas.setFont(&fonts::Font2);
    canvas.drawString("Score: " + String(spScore), 120, 12);
    drawHomeBackHint();
}

void handleSpaceTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 212)) {
        currentScreen = SCREEN_GAMES_MENU;
    } else if (ev.isDown) {
        spX = constrain((float)ev.x, 45.0f, 195.0f);
    }
}

// ============================================================================
// 6. SECRET GAME (Cosmic Star Catcher)
// ============================================================================
static float secX = 120, starX = 100, starY = 30;
static int secScore = 0;

void renderSecretGame() {
    secX = constrain(secX + imuData.tiltX * 5.5f, 45.0f, 195.0f);
    starY += 3.2f;
    if (starY > 195) {
        if (fabsf(starX - secX) < 22) secScore++;
        starY = 25; starX = 50 + random(140);
    }
    canvas.fillScreen(0x1004);
    drawAppleHeader("SECRET STARS", 0xFFE0);
    canvas.fillCircle((int)starX, (int)starY, 7, 0xFFE0);
    canvas.fillRoundRect((int)secX - 20, 192, 40, 10, 5, 0x07FF);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(TFT_WHITE, 0x1004);
    canvas.setFont(&fonts::Font4);
    canvas.drawString(String(secScore), 120, 110);
    drawHomeBackHint();
}

void handleSecretTouch(const TouchEvent& ev) {
    if (ev.gesture == GESTURE_SWIPE_DOWN || (ev.gesture == GESTURE_TAP && ev.y > 212)) {
        currentScreen = SCREEN_GAMES_MENU;
    } else if (ev.isDown) {
        secX = constrain((float)ev.x, 45.0f, 195.0f);
    }
}
