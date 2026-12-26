#pragma once
#include <U8g2lib.h>
#include "AppState.h"

void ResetPoker();
ScreenState UpdatePoker(const InputFrame& input, bool& needsRedraw);
void DrawPoker(U8G2& u8g2, const InputFrame& input);