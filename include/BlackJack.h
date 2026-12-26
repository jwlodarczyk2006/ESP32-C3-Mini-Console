#pragma once
#include <U8g2lib.h>
#include "AppState.h"

void ResetBlackjack();
ScreenState UpdateBlackjack(const InputFrame& input, bool& needsRedraw);
void DrawBlackjack(U8G2& u8g2, const InputFrame& input);