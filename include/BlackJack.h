// include/Level_2.h
#pragma once
#include <U8g2lib.h>
#include "AppState.h"

void ResetLevel2();
ScreenState UpdateLevel2(const InputFrame& input, bool& needsRedraw);
void DrawLevel2(U8G2& u8g2, const InputFrame& input);