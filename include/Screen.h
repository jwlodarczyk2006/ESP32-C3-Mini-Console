// include/Screen.h
#pragma once
#include <U8g2lib.h>
#include "AppState.h"

constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;

enum class ArrowDir { UP, DOWN, LEFT, RIGHT };

void InitializeDisplay();
ScreenState UpdateScreen(ScreenState current, const InputFrame& input, bool& needsRedraw);
void DrawScreen(ScreenState current, const InputFrame& input);

// draws an arrow inside a 7x7 cell with top-left corner at x, y
void DrawArrow(U8G2& u8g2, int x, int y, ArrowDir dir);
