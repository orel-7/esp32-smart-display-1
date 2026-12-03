#pragma once
#include <Arduino.h>

void initMediaPlayer();
bool renderCurrentMediaFrame(); // returns true if media was drawn, false if fallback to character
void nextMediaItem();
void prevMediaItem();
int getCurrentMediaIndex();
