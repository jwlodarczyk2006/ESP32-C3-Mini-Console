// src/Game2048.cpp
#include "Game2048.h"

namespace
{

}

void ResetGame2048()
{

}

ScreenState UpdateGame2048(const InputFrame& input, bool& needsRedraw)
{
    if (input.justPressed[1][0]) // Left = back to menu
    {
        needsRedraw = true;
        return ScreenState::MENU;
    }

    return ScreenState::GAME2048;
}

void DrawGame2048(U8G2& u8g2, const InputFrame& input)
{
    (void)input;

    u8g2.drawStr(0, 14, "2048");

    u8g2.drawHLine(0, 56, SCREEN_WIDTH);
    u8g2.setFont(u8g2_font_5x7_tr);
    DrawArrow(u8g2, 0, 57, ArrowDir::LEFT);
    u8g2.drawStr(9, 63, "Menu");
}