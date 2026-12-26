#pragma once
#include "Screen.h"

void ResetLevel4();
ScreenState UpdateLevel4(const InputFrame& input, bool& needsRedraw);
void DrawLevel4(U8G2& u8g2, const InputFrame& input);