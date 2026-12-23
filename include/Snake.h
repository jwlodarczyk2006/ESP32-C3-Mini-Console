#pragma once
#include <U8g2lib.h>
#include "AppState.h"

void ResetSnake();
ScreenState UpdateSnake(const InputFrame& input, bool& needsRedraw);
void DrawSnake(U8G2& u8g2, const InputFrame& input);
