// include/Screens.h
#pragma once
#include "AppState.h"

constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;

void InitializeDisplay();
ScreenState UpdateScreen(ScreenState current, const InputFrame& input, bool& needsRedraw);
void DrawScreen(ScreenState current, const InputFrame& input);