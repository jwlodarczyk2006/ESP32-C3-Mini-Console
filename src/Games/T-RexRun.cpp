#include <Arduino.h>
#include <Preferences.h> // Saving in flash memory
#include "T-RexRun.h"
#include "Screen.h"
#include "Sounds.h"

namespace
{
    // Ground line
    constexpr int GROUND_Y = 56;

    // Dino size and position
    constexpr int DINO_X = 10;
    constexpr int DINO_W = 12;
    constexpr int DINO_H = 14;

    // Physics and timing
    constexpr unsigned long FRAME_MS = 30; // one game step
    constexpr uint32_t DAY_NIGHT_SCORE_STEP = 300; // toggle day/night every X points
    
    constexpr int CACTUS_SPAWN_DELAY = 15; // random (0, x)
    constexpr int CACTUS_MIN_W = 5;
    constexpr int CACTUS_MAX_W = 8;
    constexpr int CACTUS_MIN_H = 13;
    constexpr int CACTUS_MAX_H = 16;

    constexpr float GRAVITY = 0.7f;
    constexpr float JUMP_SPEED = 7.0f;
    constexpr float START_SPEED = 2.5f;
    constexpr float MAX_SPEED = 4.5f;
    constexpr float SPEED_STEP = 0.001f;

    // Game state
    float dinoHeight = 0.0f;   // pixels above the ground
    float dinoVelocity = 0.0f; // positive = going up
    float cactusX = 0.0f;
    int cactusW = 0;
    int cactusH = 0;
    float speed = START_SPEED;
    uint32_t frameCount = 0;
    uint32_t score = 0;
    uint32_t highScore = 0;    // not cleared on reset
    bool isNight = false;
    bool gameOver = false;
    unsigned long lastFrameMs = 0;

    Preferences prefs;

    void LoadHighScore() // loading highest score
    {
        prefs.begin("trex", false);           // false = read and write
        highScore = prefs.getUInt("highestScore", 0); // 0 if nothing saved yet
        prefs.end();
    }

    void SaveHighScore() // saving highest score
    {
        prefs.begin("trex", false);
        prefs.putUInt("highestScore", highScore);
        prefs.end();
    }

    void SpawnCactus()
    {
        cactusX = SCREEN_WIDTH + random(0, CACTUS_SPAWN_DELAY); // random distance behind the screen
        cactusW = random(CACTUS_MIN_W, CACTUS_MAX_W + 1); // width
        cactusH = random(CACTUS_MIN_H, CACTUS_MAX_H + 1); // height
    }

    bool CheckCollision()
    {
        // Hitbox is a bit smaller than the drawing so player has litte handicap
        const int dinoLeft = DINO_X + 2;
        const int dinoRight = DINO_X + DINO_W - 2;

        // if player is overlaping with cactus
        const bool overlapX = cactusX < dinoRight && cactusX + cactusW > dinoLeft;
        const bool overlapY = dinoHeight < cactusH;

        return overlapX && overlapY;
    }

    void StepGame()
    {
        frameCount += 1;

        // Jump physics
        if (dinoHeight > 0.0f || dinoVelocity > 0.0f) // dino jump velocity
        {
            dinoVelocity = dinoVelocity - GRAVITY;
            dinoHeight = dinoHeight + dinoVelocity;

            if (dinoHeight <= 0.0f) // landed
            {
                dinoHeight = 0.0f;
                dinoVelocity = 0.0f;
            }
        }

        // Move cactus
        cactusX = cactusX - speed;
        if (cactusX + cactusW < 0)
        {
            SpawnCactus();
        }

        // Game gets faster as player progress
        if (speed < MAX_SPEED)
        {
            speed = speed + SPEED_STEP;
        }

        // 1 point every 3 frames
        if (frameCount % 3 == 0)
        {
            score = score + 1;
            if (DAY_NIGHT_SCORE_STEP > 0)
            {
                isNight = ((score / DAY_NIGHT_SCORE_STEP) % 2) == 1;
            }
        }

        if (CheckCollision())
        {
            gameOver = true;

            if (score > highScore)
            {
                highScore = score;
                SaveHighScore(); // only for a new record
            }

            GameOverSound(0); // 0 = natural length
        }
    }

    void DrawDino(U8G2& u8g2)
    {
        const int x = DINO_X;
        const int y = GROUND_Y - DINO_H - static_cast<int>(dinoHeight); // top of dino

        const uint8_t fg = isNight ? 0 : 1;
        const uint8_t bg = isNight ? 1 : 0;

        // Paiting dino from boxes
        u8g2.setDrawColor(fg);
        u8g2.drawBox(x + 5, y, 7, 6);     // head
        u8g2.drawBox(x + 2, y + 5, 7, 6); // body
        u8g2.drawBox(x, y + 4, 2, 5);     // tail

        u8g2.setDrawColor(bg);
        u8g2.drawPixel(x + 7, y + 1);     // eye
        u8g2.setDrawColor(fg);

        // Legs, animation using frames
        // in air both legs up
        const bool step = (frameCount / 4) % 2 == 0;
        const bool inAir = dinoHeight > 0.0f;

        u8g2.drawBox(x + 3, y + 11, 2, (inAir || step) ? 3 : 1);
        u8g2.drawBox(x + 7, y + 11, 2, (inAir || !step) ? 3 : 1);
    }

    void DrawCactus(U8G2& u8g2)
    {
        const int x = static_cast<int>(cactusX);
        const int y = GROUND_Y - cactusH;

        u8g2.setDrawColor(isNight ? 0 : 1);
        u8g2.drawBox(x + 1, y, cactusW - 2, cactusH); // trunk
        u8g2.drawBox(x, y + 3,1, 4);                 // left arm
        u8g2.drawBox(x + cactusW - 1, y + 2, 1, 4);   // right arm
    }
}

void ResetLevel1()
{
    LoadHighScore();
    dinoHeight = 0.0f;
    dinoVelocity = 0.0f;
    speed = START_SPEED;
    frameCount = 0;
    score = 0;
    isNight = false;
    gameOver = false;
    lastFrameMs = millis();
    SpawnCactus();
}

ScreenState UpdateLevel1(const InputFrame& input, bool& needsRedraw)
{
    if (gameOver)
    {
        if (input.justPressed[1][0]) // Left = back to menu
        {
            StopSound();
            SelectSound(0);
            needsRedraw = true;
            return ScreenState::MENU;
        }
        if (input.justPressed[0][1]) // Right/Confirm = play again
        {
            StopSound();
            SelectSound(0);
            ResetLevel1();
            needsRedraw = true;
        }
        return ScreenState::TREXRUN;
    }

    if (input.justPressed[0][0] && dinoHeight <= 0.0f) // Up = jump
    {
        dinoVelocity = JUMP_SPEED;
        JumpSound(0);
    }

    const unsigned long now = millis();
    if (now - lastFrameMs >= FRAME_MS)
    {
        lastFrameMs = now;
        StepGame();
        needsRedraw = true;
    }

    return ScreenState::TREXRUN;
}

void DrawLevel1(U8G2& u8g2, const InputFrame& input)
{
    (void)input;

    const uint8_t fg = isNight ? 0 : 1;
    const uint8_t bg = isNight ? 1 : 0;

    if (isNight)
    {
        u8g2.setDrawColor(1);
        u8g2.drawBox(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT); // night background
    }

    u8g2.setDrawColor(fg);
    u8g2.drawHLine(0, GROUND_Y, SCREEN_WIDTH); // ground
    DrawCactus(u8g2);
    DrawDino(u8g2);

    // Score
    u8g2.setDrawColor(fg);
    u8g2.setFont(u8g2_font_5x7_tr);
    char text[32];
    snprintf(text, sizeof(text), "HI: %lu S: %lu",
             static_cast<unsigned long>(highScore),
             static_cast<unsigned long>(score));
    u8g2.drawStr(SCREEN_WIDTH - u8g2.getStrWidth(text), 8, text); // right side

    // Button instructions under the ground
    if (gameOver)
    {
        DrawArrow(u8g2, 0, 57, ArrowDir::LEFT);
        u8g2.drawStr(9, 63, "Menu");

        DrawArrow(u8g2, 50, 57, ArrowDir::RIGHT);
        u8g2.drawStr(59, 63, "New");
    }
    else
    {
        DrawArrow(u8g2, 0, 57, ArrowDir::UP);
        u8g2.drawStr(9, 63, "Jump");
    }

    // Result box
    if (gameOver)
    {
        const char* message = "GAME OVER";

        u8g2.setFont(u8g2_font_helvB10_tr);
        const int boxW = u8g2.getStrWidth(message) + 14;
        const int boxH = 22;
        const int boxX = (SCREEN_WIDTH - boxW) / 2;
        const int boxY = 20;

        u8g2.setDrawColor(bg);
        u8g2.drawRBox(boxX, boxY, boxW, boxH, 3); // clear background
        u8g2.setDrawColor(fg);
        u8g2.drawRFrame(boxX, boxY, boxW, boxH, 3);
        u8g2.drawStr(boxX + 7, boxY + 16, message);
    }

    u8g2.setDrawColor(1);
}
