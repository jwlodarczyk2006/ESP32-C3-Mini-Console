#pragma once
#include <U8g2lib.h>
#include "AppState.h"

void ResetDinoRun();
ScreenState UpdateDinoRun(const InputFrame& input, bool& needsRedraw);
void DrawDinoRun(U8G2& u8g2, const InputFrame& input);