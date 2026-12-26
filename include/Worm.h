#pragma once
#include <U8g2lib.h>
#include "AppState.h"

void ResetWorm();
ScreenState UpdateWorm(const InputFrame& input, bool& needsRedraw);
void DrawWorm(U8G2& u8g2, const InputFrame& input);
