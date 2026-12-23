#pragma once
#include <U8g2lib.h>
#include "AppState.h"

void ResetTetris();
ScreenState UpdateTetris(const InputFrame& input, bool& needsRedraw);
void DrawTetris(U8G2& u8g2, const InputFrame& input);
