#pragma once
#include "Screen.h"

void ResetMemory();
ScreenState UpdateMemory(const InputFrame& input, bool& needsRedraw);
void DrawMemory(U8G2& u8g2, const InputFrame& input);
