// src/Level2Screen.cpp
#include "Level_2.h"

namespace
{

}

void ResetLevel2()
{

}

ScreenState UpdateLevel2(const InputFrame& input, bool& needsRedraw)
{
    return ScreenState::LEVEL_2;
}

void DrawLevel2(U8G2& u8g2, const InputFrame& input)
{
    (void)input;

    u8g2.drawStr(0, 14, "Level 2");

}