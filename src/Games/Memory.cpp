// src/Memory.cpp
#include "Memory.h"

namespace
{

}

void ResetMemory()
{

}

ScreenState UpdateMemory(const InputFrame& input, bool& needsRedraw)
{
    if (input.justPressed[1][0]) // Left = back to menu
    {
        needsRedraw = true;
        return ScreenState::MENU;
    }

    return ScreenState::MEMORY;
}

void DrawMemory(U8G2& u8g2, const InputFrame& input)
{
    (void)input;

    u8g2.drawStr(0, 14, "Memory");

    u8g2.drawHLine(0, 56, SCREEN_WIDTH);
    u8g2.setFont(u8g2_font_5x7_tr);
    DrawArrow(u8g2, 0, 57, ArrowDir::LEFT);
    u8g2.drawStr(9, 63, "Menu");
}