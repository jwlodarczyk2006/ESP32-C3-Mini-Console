#pragma once
#include <U8g2lib.h>
#include "AppState.h"

void ResetLevel3();
ScreenState UpdateLevel3(const InputFrame& input, bool& needsRedraw);
void DrawLevel3(U8G2& u8g2, const InputFrame& input);