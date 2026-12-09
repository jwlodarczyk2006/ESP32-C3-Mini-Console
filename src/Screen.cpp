// src/Screen.cpp
#include <Wire.h>
#include <U8g2lib.h>
#include "Screen.h"
#include "Level_1.h"
#include "Level_2.h"
#include "LoadingScreen.h"

namespace
{
    constexpr int PIN_SDA = 8;
    constexpr int PIN_SCL = 9;

    U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset= */ U8X8_PIN_NONE);

    int menuIndex = 0;
    constexpr int MENU_COUNT = 2;

    ScreenState UpdateMenu(const InputFrame& input, bool& needsRedraw)
    {
        if (input.justPressed[0][0]) // Up
        {
            if (menuIndex - 1 < 0)
            {
                menuIndex = 0;
            }
            else
            {
                menuIndex = menuIndex - 1;
            }
            needsRedraw = true;
        }
        else if (input.justPressed[1][1]) // Down
        {
            menuIndex = (menuIndex + 1) % MENU_COUNT;
            needsRedraw = true;
        }

        // Selecting Levels
        if (input.justPressed[0][1]) // Confirm
        {
            needsRedraw = true;
            if (menuIndex == 0)
            {
                ResetLevel1();
                return ScreenState::LEVEL_1;
            }
            if (menuIndex == 1)
            {
                ResetLevel2();
                return ScreenState::LEVEL_2;
            }
        }

        return ScreenState::MENU;
    }

    void DrawMenu()
    {
        u8g2.setFont(u8g2_font_ncenB08_tr);// Title font
        u8g2.drawStr(0, 14, "GAME SELECTION");

        const char* items[MENU_COUNT] = {"T-Rex run", "Level 2"};

        u8g2.setFont(u8g2_font_ncenR08_tr); // Levels font

        for (int i = 0; i < MENU_COUNT; i = i + 1)
        {
            char row[28];
            snprintf(row, sizeof(row), "%s %s", (i == menuIndex ? ">" : " "), items[i]); // selected indicator
            u8g2.drawStr(0, 26 + i * 12, row);

        }
    }
}

void InitializeDisplay()
{
    Wire.begin(PIN_SDA, PIN_SCL);
    u8g2.begin();
}

ScreenState UpdateScreen(ScreenState current, const InputFrame& input, bool& needsRedraw)
{
    if (current == ScreenState::LOADING)
    {
        return UpdateLoadingScreen(input, needsRedraw);
    }
    if (current == ScreenState::MENU)
    {
        return UpdateMenu(input, needsRedraw);
    }
    if (current == ScreenState::LEVEL_1)
    {
        return UpdateLevel1(input, needsRedraw);
    }
    if (current == ScreenState::LEVEL_2)
    {
        return UpdateLevel2(input, needsRedraw);
    }

    return UpdateMenu(input, needsRedraw);
}

void DrawScreen(ScreenState current, const InputFrame& input)
{
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB08_tr);

    if (current == ScreenState::LOADING)
    {
        DrawLoadingScreen(u8g2, input);
    }
    else if (current == ScreenState::MENU)
    {
        DrawMenu();
    }
    else if (current == ScreenState::LEVEL_1)
    {
        DrawLevel1(u8g2, input);
    }
    else if (current == ScreenState::LEVEL_2)
    {
        DrawLevel2(u8g2, input);
    }

    u8g2.sendBuffer();
}