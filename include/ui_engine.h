#pragma once
#include <Arduino.h>

enum GestureType {
    GESTURE_NONE = 0,
    GESTURE_TAP,
    GESTURE_SWIPE_LEFT,
    GESTURE_SWIPE_RIGHT,
    GESTURE_SWIPE_UP,
    GESTURE_SWIPE_DOWN,
    GESTURE_LONG_PRESS
};

struct TouchEvent {
    GestureType gesture = GESTURE_NONE;
    int16_t x = 0;
    int16_t y = 0;
    bool isDown = false;
};

TouchEvent pollTouch();
void drawAppleHeader(const char* title, uint16_t accentColor);
void drawHomeBackHint();
void drawBrightnessOverlay();
bool handleBrightnessOverlayTouch(const TouchEvent& ev);
