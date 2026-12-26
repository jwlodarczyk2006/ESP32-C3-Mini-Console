#pragma once
#include "Screen.h"

void ResetAlienMaze();
ScreenState UpdateAlienMaze(const InputFrame& input, bool& needsRedraw);
void DrawAlienMaze(U8G2& u8g2, const InputFrame& input);