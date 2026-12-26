// src/Level4Screen.cpp
#include <Arduino.h>
#include "AlienMaze.h"
#include "Sounds.h"

namespace
{
    constexpr int COLS = 17;
    constexpr int ROWS = 9;
    constexpr int TILE = 6; // pixels
    constexpr int ALIEN_COUNT = 2;
    constexpr unsigned long PLAYER_STEP_MS = 220;
    constexpr unsigned long ALIEN_STEP_MS = 360;
    constexpr unsigned long POWER_MS = 6000; // how long the robot can eat aliens
    constexpr unsigned long ALIEN_RESPAWN_DELAY_MS = 3000; // eaten alien comes back after this time
    constexpr unsigned long FRAME_MS = 30; // screen refresh during the game

    // # Wall, . Dot, O Power ball
    constexpr int MAZE_COUNT = 3; // number of mazes below

    const char* const MAZES[MAZE_COUNT][ROWS] =
    {
        // maze 1
        {
            "#################",
            "#.......#.......#",
            "#.##.##.#.##.##.#",
            "#...............#",
            "#.##.#.###.#.##.#",
            "#....#..#..#....#",
            "#.##.##.#.##.##.#",
            "#O.............O#",
            "#################"
        },
        // maze 2
        {
            "#################",
            "#.......O.......#",
            "#.###.#####.###.#",
            "#O.............O#",
            "###.#.##.##.#.###",
            "#...#...#...#...#",
            "#.#####.#.#####.#",
            "#...............#",
            "#################"
        },
        // maze 3
        {
            "#################",
            "#...#.......#...#",
            "#.#.#.##.##.#.#.#",
            "#O#...........#O#",
            "#.####.#.#.####.#",
            "#......#.#......#",
            "#.##.#.....#.##.#",
            "#....#.....#....#",
            "#################"
        }
    };

    // 5x5 pictures, one number is one row of pixels
    const uint8_t ROBOT[5] = { 0b01110, 0b10001, 0b10101, 0b10001, 0b01110 };
    const uint8_t ALIEN[5] = { 0b10001, 0b01110, 0b10101, 0b11111, 0b10101 };

    const uint8_t SCARED[5] = { 0b10001, 0b01110, 0b01010, 0b01110, 0b10101 }; // alien you can eat

    struct Actor
    {
        int x;  // column
        int y;  // row
        int dx; // direction
        int dy;
        int prevX; // tile before the last move
        int prevY;
    };

    int mazeIndex = 0; // maze used in this game
    Actor player;
    Actor aliens[ALIEN_COUNT];
    int wantDx = 0; // direction chosen with buttons
    int wantDy = 0;
    bool dots[ROWS][COLS];
    int dotsLeft = 0;
    bool balls[ROWS][COLS]; // power balls
    bool powered = false;
    unsigned long powerStartMs = 0;
    int score = 0;
    bool gameOver = false;
    unsigned long gameOverMs = 0; // when the game ended
    constexpr unsigned long RESTART_DELAY_MS = 500;
    bool won = false;
    unsigned long lastPlayerMs = 0;
    unsigned long lastAlienMs = 0;
    unsigned long lastFrameMs = 0;
    bool eaten[ALIEN_COUNT]; // true = alien is not on the board
    unsigned long eatenMs[ALIEN_COUNT];

    bool IsOpen(int x, int y)
    {
        return MAZES[mazeIndex][y][x] != '#';
    }

    void SendAlienHome(int i)
    {
        const int homeX = (i == 0) ? 1 : 15;
        aliens[i] = { homeX, 1, 0, 0, homeX, 1 };
    }

    void CheckCaught()
    {
        for (int i = 0; i < ALIEN_COUNT; i++)
        {
            if (!eaten[i] && !gameOver && aliens[i].x == player.x && aliens[i].y == player.y)
            {
                if (powered) // robot eats the alien
                {
                    SendAlienHome(i);
                    eaten[i] = true;
                    eatenMs[i] = millis();
                    score += 10;
                    EatSound(0);
                }
                else
                {
                    gameOver = true;
                    gameOverMs = millis();
                    GameOverSound(0);
                }
            }
        }
    }

    void MovePlayer()
    {
        player.prevX = player.x;
        player.prevY = player.y;

        // turn only if there is no wall
        if (IsOpen(player.x + wantDx, player.y + wantDy))
        {
            player.dx = wantDx;
            player.dy = wantDy;
        }

        if (!IsOpen(player.x + player.dx, player.y + player.dy))
        {
            return; // wall ahead
        }

        player.x += player.dx;
        player.y += player.dy;

        if (dots[player.y][player.x])
        {
            dots[player.y][player.x] = false;
            dotsLeft--;
            score++;
            if (!powered) AlienEatSound(0);

            if (dotsLeft == 0)
            {
                gameOver = true;
                gameOverMs = millis();
                won = true;
                WinSound(0);
                return;
            }
        }

        if (balls[player.y][player.x])
        {
            balls[player.y][player.x] = false;
            powered = true;
            powerStartMs = millis();
        }

        // different sound on every move while powered
        if (powered && !IsSoundPlaying())
        {
            AlienPowerSound(0);
        }

        CheckCaught();
    }

    void MoveAlien(Actor& alien)
    {
        // Alien cant go back and cant go into walls
        const int dirs[4][2] = { {0, -1}, {0, 1}, {-1, 0}, {1, 0} };
        int options[4];
        int count = 0;
        int best = -1;
        int bestDistance = 1000;

        alien.prevX = alien.x;
        alien.prevY = alien.y;

        for (int i = 0; i < 4; i++)
        {
            const int nx = alien.x + dirs[i][0];
            const int ny = alien.y + dirs[i][1];
            const bool back = dirs[i][0] == -alien.dx && dirs[i][1] == -alien.dy;

            if (!IsOpen(nx, ny) || back)
            {
                continue;
            }

            options[count++] = i;

            const int distance = abs(nx - player.x) + abs(ny - player.y);
            if (distance < bestDistance)
            {
                bestDistance = distance;
                best = i;
            }
        }

        if (count == 0) // dead end, go back
        {
            alien.dx = -alien.dx;
            alien.dy = -alien.dy;
        }
        else
        {
            // 50% chase the player, 50% random
            const int pick = (!powered && random(0, 2) == 0) ? best : options[random(0, count)];
            alien.dx = dirs[pick][0];
            alien.dy = dirs[pick][1];
        }

        alien.x += alien.dx;
        alien.y += alien.dy;
    }

    void DrawSprite(U8G2& u8g2, const Actor& actor, const uint8_t* picture,
                    unsigned long lastMs, unsigned long stepMs)
    {
        // how much of the step is done (0..stepMs)
        unsigned long elapsed = millis() - lastMs;
        if (elapsed > stepMs || gameOver) elapsed = stepMs;

        // position in pixels between the old and the new tile
        const int px = actor.prevX * TILE + (actor.x - actor.prevX) * TILE * static_cast<int>(elapsed) / static_cast<int>(stepMs);
        const int py = actor.prevY * TILE + (actor.y - actor.prevY) * TILE * static_cast<int>(elapsed) / static_cast<int>(stepMs);

        for (int row = 0; row < 5; row++)
        {
            for (int col = 0; col < 5; col++)
            {
                if (picture[row] & (1 << (4 - col)))
                {
                    u8g2.drawPixel(px + col, py + row);
                }
            }
        }
    }
}

void ResetAlienMaze()
{
    dotsLeft = 0;
    mazeIndex = random(0, MAZE_COUNT); // pick a random maze

    for (int y = 0; y < ROWS; y++)
    {
        for (int x = 0; x < COLS; x++)
        {
            dots[y][x] = MAZES[mazeIndex][y][x] == '.';
            balls[y][x] = MAZES[mazeIndex][y][x] == 'O';
            if (dots[y][x]) dotsLeft++;
        }
    }

    player = { 8, 7, 0, 0, 8, 7 };
    aliens[0] = { 1, 1, 0, 0, 1, 1 };
    aliens[1] = { 15, 1, 0, 0, 15, 1 };

    // no dot under the player
    dots[player.y][player.x] = false;
    dotsLeft--;

    wantDx = 0;
    wantDy = 0;
    score = 0;
    gameOver = false;
    won = false;
    powered = false;
    for (int i = 0; i < ALIEN_COUNT; i++)
    {
        eaten[i] = false;
    }
    lastPlayerMs = millis();
    lastAlienMs = millis();
}

ScreenState UpdateAlienMaze(const InputFrame& input, bool& needsRedraw)
{
    if (gameOver)
    {
        if (millis() - gameOverMs < RESTART_DELAY_MS) // too early
        {
            return ScreenState::ALIENMAZE;
        }

        if (input.justPressed[1][0]) // Left = menu
        {
            StopSound();
            needsRedraw = true;
            return ScreenState::MENU;
        }
        if (input.justPressed[0][1]) // Right = new game
        {
            StopSound();
            ResetAlienMaze();
            needsRedraw = true;
        }
        return ScreenState::ALIENMAZE;
    }

    if (input.justPressed[0][0])      { wantDx = 0;  wantDy = -1; } // Up
    else if (input.justPressed[1][1]) { wantDx = 0;  wantDy = 1;  } // Down
    else if (input.justPressed[1][0]) { wantDx = -1; wantDy = 0;  } // Left
    else if (input.justPressed[0][1]) { wantDx = 1;  wantDy = 0;  } // Right

    const unsigned long now = millis();

    if (powered && now - powerStartMs >= POWER_MS) // power is over
    {
        powered = false;
    }

    // bring eaten aliens back, but never on top of the robot
    for (int i = 0; i < ALIEN_COUNT; i++)
    {
        const bool robotAtHome = player.x == aliens[i].x && player.y == aliens[i].y;

        if (eaten[i] && !robotAtHome && now - eatenMs[i] >= ALIEN_RESPAWN_DELAY_MS)
        {
            eaten[i] = false;
            needsRedraw = true;
        }
    }

    if (now - lastPlayerMs >= PLAYER_STEP_MS)
    {
        lastPlayerMs = now;
        MovePlayer();
        needsRedraw = true;
    }

    // aliens wait for the first button
    const bool started = wantDx != 0 || wantDy != 0;

    if (started && !gameOver && now - lastAlienMs >= ALIEN_STEP_MS)
    {
        lastAlienMs = now;
        for (int i = 0; i < ALIEN_COUNT; i++)
        {
            if (!eaten[i]) MoveAlien(aliens[i]);
        }
        CheckCaught();
        needsRedraw = true;
    }

    // redraw often, so the movement is smooth
    if (now - lastFrameMs >= FRAME_MS)
    {
        lastFrameMs = now;
        needsRedraw = true;
    }

    return ScreenState::ALIENMAZE;
}

void DrawAlienMaze(U8G2& u8g2, const InputFrame& input)
{
    (void)input;

    // maze
    for (int y = 0; y < ROWS; y++)
    {
        for (int x = 0; x < COLS; x++)
        {
            if (!IsOpen(x, y))
            {
                u8g2.drawBox(x * TILE + 1, y * TILE + 1, 3, 3);
            }
            else if (dots[y][x])
            {
                u8g2.drawPixel(x * TILE + 2, y * TILE + 2);
            }
            else if (balls[y][x])
            {
                u8g2.drawCircle(x * TILE + 2, y * TILE + 2, 2);
            }
        }
    }

    DrawSprite(u8g2, player, ROBOT, lastPlayerMs, PLAYER_STEP_MS);
    for (int i = 0; i < ALIEN_COUNT; i++)
    {
        if (eaten[i]) continue; // hidden until it comes back
        DrawSprite(u8g2, aliens[i], powered ? SCARED : ALIEN, lastAlienMs, ALIEN_STEP_MS);
    }

    // score on the right side
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(103, 8, "Score");
    char text[12];
    snprintf(text, sizeof(text), "%d", score);
    u8g2.drawStr(103, 18, text);

    u8g2.drawHLine(0, 56, SCREEN_WIDTH); // same line as in dino

    // input instructions
    if (gameOver)
    {
        DrawArrow(u8g2, 0, 57, ArrowDir::LEFT);
        u8g2.drawStr(9, 63, "Menu");
        DrawArrow(u8g2, 50, 57, ArrowDir::RIGHT);
        u8g2.drawStr(59, 63, "New");

        // result box
        const char* message = won ? "YOU WIN!" : "GAME OVER";
        u8g2.setFont(u8g2_font_helvB10_tr);
        const int boxW = u8g2.getStrWidth(message) + 14;
        const int boxX = (SCREEN_WIDTH - boxW) / 2;

        u8g2.setDrawColor(0);
        u8g2.drawRBox(boxX, 16, boxW, 22, 3);
        u8g2.setDrawColor(1);
        u8g2.drawRFrame(boxX, 16, boxW, 22, 3);
        u8g2.drawStr(boxX + 7, 32, message);
    }
    else
    {
        DrawArrow(u8g2, 0, 57, ArrowDir::LEFT);
        DrawArrow(u8g2, 9, 57, ArrowDir::UP);
        DrawArrow(u8g2, 18, 57, ArrowDir::DOWN);
        DrawArrow(u8g2, 27, 57, ArrowDir::RIGHT);
        u8g2.drawStr(36, 63, "Move");
    }
}
