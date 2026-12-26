#pragma once
#include "Screen.h"

void ResetGame2048();
ScreenState UpdateGame2048(const InputFrame& input, bool& needsRedraw);
void DrawGame2048(U8G2& u8g2, const InputFrame& input);
