// include/LoadingScreen.h
#pragma once
#include <U8g2lib.h>
#include "AppState.h"

void ResetLoadingScreen();
ScreenState UpdateLoadingScreen(const InputFrame& input, bool& needsRedraw);
void DrawLoadingScreen(U8G2& u8g2, const InputFrame& input);