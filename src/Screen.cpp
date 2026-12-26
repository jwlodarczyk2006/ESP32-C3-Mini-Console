// src/Screen.cpp
#include <Wire.h>
#include <U8g2lib.h>
#include "Screen.h"
#include "DinoRun.h"
#include "Worm.h"
#include "AlienMaze.h"
#include "FallingBlocks.h"
#include "JumpingBird.h"
#include "Game2048.h"
#include "Memory.h"
#include "Poker.h"
#include "BlackJack.h"
#include "LoadingScreen.h"
#include "Sounds.h"

namespace
{
    constexpr int PIN_SDA = 8;
    constexpr int PIN_SCL = 9;

    U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset= */ U8X8_PIN_NONE);

    int menuIndex = 0;
    int menuScroll = 0;
    constexpr int MENU_COUNT = 9;
    constexpr int MENU_VISIBLE_ROWS = 3;
    constexpr int GROUND_Y = 56;

    void ClampMenuScroll()
    {
        if (menuIndex < menuScroll)
        {
            menuScroll = menuIndex;
        }
        else if (menuIndex >= menuScroll + MENU_VISIBLE_ROWS)
        {
            menuScroll = menuIndex - MENU_VISIBLE_ROWS + 1;
        }

        const int maxScroll = MENU_COUNT - MENU_VISIBLE_ROWS;
        if (menuScroll < 0)
        {
            menuScroll = 0;
        }
        else if (menuScroll > maxScroll)
        {
            menuScroll = maxScroll;
        }
    }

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
            ClampMenuScroll();
            MoveSound(0);
            needsRedraw = true;
        }
        else if (input.justPressed[1][1]) // Down
        {
            if (menuIndex + 1 >= MENU_COUNT)
            {

            }
            else
            {
                menuIndex = menuIndex + 1;
            }

            ClampMenuScroll();
            MoveSound(0);
            needsRedraw = true;
        }

        // Selecting Levels
        if (input.justPressed[0][1]) // Right/Confirm
        {
            StopSound();
            SelectSound(0);
            needsRedraw = true;
            if (menuIndex == 0)
            {
                ResetDinoRun();
                return ScreenState::DINORUN;
            }
            if (menuIndex == 1)
            {
                ResetWorm();
                return ScreenState::WORM;
            }
            if (menuIndex == 2)
            {
                ResetAlienMaze();
                return ScreenState::ALIENMAZE;
            }
            if (menuIndex == 3)
            {
                ResetFallingBlocks();
                return ScreenState::FALLINGBLOCKS;
            }
            if (menuIndex == 4)
            {
                ResetJumpingBird();
                return ScreenState::JUMPINGBIRD;
            }
            if (menuIndex == 5)
            {
                ResetGame2048();
                return ScreenState::GAME2048;
            }
            if (menuIndex == 6)
            {
                ResetMemory();
                return ScreenState::MEMORY;
            }
            if (menuIndex == 7)
            {
                ResetPoker();
                return ScreenState::POKER;
            }
            if (menuIndex == 8)
            {
                ResetBlackjack();
                return ScreenState::BLACKJACK;
            }
        }

        return ScreenState::MENU;
    }

    void DrawMenu()
    {
        ClampMenuScroll();

        u8g2.setFont(u8g2_font_ncenB08_tr);// Title font
        u8g2.drawStr(0, 14, "GAME SELECTION");

        const char* items[MENU_COUNT] = {"Dino Run", "Worm", "Alien Maze", "Falling Blocks", "Jumping Bird", "2048", "Memory", "Poker", "Blackjack"};

        u8g2.setFont(u8g2_font_ncenR08_tr); // Levels font

        for (int rowIdx = 0; rowIdx < MENU_VISIBLE_ROWS; rowIdx = rowIdx + 1)
        {
            const int itemIdx = menuScroll + rowIdx;
            if (itemIdx >= MENU_COUNT)
            {
                break;
            }
            char row[28];
            snprintf(row, sizeof(row), "%s %s", (itemIdx == menuIndex ? ">" : " "), items[itemIdx]); // selected indicator
            u8g2.drawStr(0, 27 + rowIdx * 10, row);
        }

        // Scroll indicators on the right
        u8g2.setFont(u8g2_font_5x7_tr);
        // if there are more games down or up than visible arrows will be shown
        if (menuScroll > 0)
        {
            DrawArrow(u8g2, SCREEN_WIDTH - 9, 20, ArrowDir::UP);
        }
        if (menuScroll + MENU_VISIBLE_ROWS < MENU_COUNT)
        {
            DrawArrow(u8g2, SCREEN_WIDTH - 9, 37, ArrowDir::DOWN);
        }

        // Bottom instruction bar matching games
        u8g2.drawHLine(0, GROUND_Y, SCREEN_WIDTH);
        DrawArrow(u8g2, 0, 57, ArrowDir::UP);
        DrawArrow(u8g2, 9, 57, ArrowDir::DOWN);
        u8g2.drawStr(18, 63, "Move");

        DrawArrow(u8g2, 50, 57, ArrowDir::RIGHT);
        u8g2.drawStr(59, 63, "Select");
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
    if (current == ScreenState::DINORUN)
    {
        return UpdateDinoRun(input, needsRedraw);
    }
    if (current == ScreenState::WORM)
    {
        return UpdateWorm(input, needsRedraw);
    }
    if (current == ScreenState::ALIENMAZE)
    {
        return UpdateAlienMaze(input, needsRedraw);
    }
    if (current == ScreenState::FALLINGBLOCKS)
    {
        return UpdateFallingBlocks(input, needsRedraw);
    }
    if (current == ScreenState::JUMPINGBIRD)
    {
        return UpdateJumpingBird(input, needsRedraw);
    }
    if (current == ScreenState::GAME2048)
    {
        return UpdateGame2048(input, needsRedraw);
    }
    if (current == ScreenState::MEMORY)
    {
        return UpdateMemory(input, needsRedraw);
    }
    if (current == ScreenState::POKER)
    {
        return UpdatePoker(input, needsRedraw);
    }
    if (current == ScreenState::BLACKJACK)
    {
        return UpdateBlackjack(input, needsRedraw);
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
    else if (current == ScreenState::DINORUN)
    {
        DrawDinoRun(u8g2, input);
    }
    else if (current == ScreenState::WORM)
    {
        DrawWorm(u8g2, input);
    }
    else if (current == ScreenState::ALIENMAZE)
    {
        DrawAlienMaze(u8g2, input);
    }
    else if (current == ScreenState::FALLINGBLOCKS)
    {
        DrawFallingBlocks(u8g2, input);
    }
    else if (current == ScreenState::JUMPINGBIRD)
    {
        DrawJumpingBird(u8g2, input);
    }
    else if (current == ScreenState::GAME2048)
    {
        DrawGame2048(u8g2, input);
    }
    else if (current == ScreenState::MEMORY)
    {
        DrawMemory(u8g2, input);
    }
    else if (current == ScreenState::POKER)
    {
        DrawPoker(u8g2, input);
    }
    else if (current == ScreenState::BLACKJACK)
    {
        DrawBlackjack(u8g2, input);
    }

    u8g2.sendBuffer();
}

// drawing input symbols, every arrow fits in a 7x7 cell with top-left corner at x, y
void DrawArrow(U8G2& u8g2, int x, int y, ArrowDir dir)
{
    switch (dir)
    {
    case ArrowDir::RIGHT:
        u8g2.drawLine(x, y + 3, x + 6, y + 3);
        u8g2.drawLine(x + 4, y + 1, x + 6, y + 3);
        u8g2.drawLine(x + 4, y + 5, x + 6, y + 3);
        break;

    case ArrowDir::LEFT:
        u8g2.drawLine(x, y + 3, x + 6, y + 3);
        u8g2.drawLine(x, y + 3, x + 2, y + 1);
        u8g2.drawLine(x, y + 3, x + 2, y + 5);
        break;

    case ArrowDir::UP:
        u8g2.drawLine(x + 3, y, x + 3, y + 6);
        u8g2.drawLine(x + 3, y, x + 1, y + 2);
        u8g2.drawLine(x + 3, y, x + 5, y + 2);
        break;

    case ArrowDir::DOWN:
        u8g2.drawLine(x + 3, y, x + 3, y + 6);
        u8g2.drawLine(x + 3, y + 6, x + 1, y + 4);
        u8g2.drawLine(x + 3, y + 6, x + 5, y + 4);
        break;
    }
}