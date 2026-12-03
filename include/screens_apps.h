#pragma once
#include "ui_engine.h"

void renderTimerScreen();
void handleTimerTouch(const TouchEvent& ev);

void renderCalcScreen();
void handleCalcTouch(const TouchEvent& ev);

void renderFocusScreen();
void handleFocusTouch(const TouchEvent& ev);

void renderStepsScreen();
void handleStepsTouch(const TouchEvent& ev);

void renderSettingsScreen();
void handleSettingsTouch(const TouchEvent& ev);

void renderAboutScreen();
void handleAboutTouch(const TouchEvent& ev);
