#pragma once
#include "Screen.h"

void ResetJumpingBird();
ScreenState UpdateJumpingBird(const InputFrame& input, bool& needsRedraw);
void DrawJumpingBird(U8G2& u8g2, const InputFrame& input);
