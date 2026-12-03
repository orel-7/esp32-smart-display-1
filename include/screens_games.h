#pragma once
#include "ui_engine.h"

void renderGamesMenuScreen();
void handleGamesMenuTouch(const TouchEvent& ev);

void renderRaycastGame();
void handleRaycastTouch(const TouchEvent& ev);

void renderReactionGame();
void handleReactionTouch(const TouchEvent& ev);

void renderSnakeGame();
void handleSnakeTouch(const TouchEvent& ev);

void renderMazeGame();
void handleMazeTouch(const TouchEvent& ev);

void renderSpaceGame();
void handleSpaceTouch(const TouchEvent& ev);

void renderSecretGame();
void handleSecretTouch(const TouchEvent& ev);
