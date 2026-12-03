#pragma once
#include "ui_engine.h"

void renderHomeScreen();
void handleHomeTouch(const TouchEvent& ev);

void renderMenuScreen();
void handleMenuTouch(const TouchEvent& ev);

void renderNowScreen();
void handleNowTouch(const TouchEvent& ev);

void renderBizCardScreen();
void handleBizCardTouch(const TouchEvent& ev);
