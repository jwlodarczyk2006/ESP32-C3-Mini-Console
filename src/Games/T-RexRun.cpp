// src/Level1Screen.cpp
#include "T-RexRun.h"

namespace
{

}

void ResetLevel1()
{

}

ScreenState UpdateLevel1(const InputFrame& input, bool& needsRedraw)
{
    return ScreenState::TREXRUN;
}

void DrawLevel1(U8G2& u8g2, const InputFrame& input)
{
    (void)input;

    u8g2.drawStr(0, 14, "Level 1");

}