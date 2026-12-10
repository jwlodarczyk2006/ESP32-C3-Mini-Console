// include/Level_1.h
#pragma once
#include <U8g2lib.h>
#include "AppState.h"

void ResetLevel1();
ScreenState UpdateLevel1(const InputFrame& input, bool& needsRedraw);
void DrawLevel1(U8G2& u8g2, const InputFrame& input);