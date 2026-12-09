// src/Level1Screen.cpp
#include "Level_1.h"

namespace
{

}

void ResetLevel1()
{

}

ScreenState UpdateLevel1(const InputFrame& input, bool& needsRedraw)
{
    return ScreenState::LEVEL_1;
}

void DrawLevel1(U8G2& u8g2, const InputFrame& input)
{
    (void)input;

    u8g2.drawStr(0, 14, "Level 1");

}