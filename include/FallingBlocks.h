#pragma once
#include <U8g2lib.h>
#include "AppState.h"

void ResetFallingBlocks();
ScreenState UpdateFallingBlocks(const InputFrame& input, bool& needsRedraw);
void DrawFallingBlocks(U8G2& u8g2, const InputFrame& input);
