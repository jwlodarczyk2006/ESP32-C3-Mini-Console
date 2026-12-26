#include <Arduino.h>
#include <Preferences.h> // Saving in flash memory
#include "FallingBlocks.h"
#include "Screen.h"
#include "Sounds.h"

namespace
{
    // Board dimensions (in cells)
    constexpr int BOARD_COLS = 10;
    constexpr int BOARD_ROWS = 14;
    constexpr int CELL_SIZE = 3;
    constexpr int GROUND_Y = 56;
    constexpr int PLAY_TOP = GROUND_Y - BOARD_ROWS * CELL_SIZE; // 14
    constexpr int BOARD_LEFT = (SCREEN_WIDTH - BOARD_COLS * CELL_SIZE) / 2;

    // Timing and input handicap
    constexpr unsigned long FALL_MS = 550;
    constexpr unsigned long INPUT_BUFFER_MS = 120; // small handicap for late input
    constexpr unsigned long DRAW_MS = 30;          // screen refresh

    constexpr int PIECE_COUNT = 7;
    constexpr int ROTATION_COUNT = 4;

    // 4x4 piece rotation masks (bit 15 = top-left, bit 0 = bottom-right)
    const uint16_t PIECES[PIECE_COUNT][ROTATION_COUNT] =
    {
        // I
        { 0x0F00, 0x2222, 0x00F0, 0x4444 },
        // O
        { 0x6600, 0x6600, 0x6600, 0x6600 },
        // T
        { 0x0E40, 0x4C40, 0x4E00, 0x4640 },
        // S
        { 0x06C0, 0x8C40, 0x6C00, 0x4620 },
        // Z
        { 0x0C60, 0x4C80, 0xC600, 0x2640 },
        // J
        { 0x0E20, 0x44C0, 0x8E00, 0x6440 },
        // L
        { 0x0E80, 0xC440, 0x2E00, 0x4460 }
    };

    // Game state
    uint8_t board[BOARD_ROWS][BOARD_COLS];
    int pieceType = 0;
    int rotation = 0;
    int pieceX = 0;
    int pieceY = 0;

    int bufferedAction = 0; // 0 = none, 1 = left, 2 = right, 3 = rotate right, 4 = rotate left
    unsigned long bufferedActionMs = 0;

    uint32_t score = 0;
    uint32_t highScore = 0; // not cleared on reset
    bool gameOver = false;
    unsigned long gameOverMs = 0; // when the game ended
    constexpr unsigned long RESTART_DELAY_MS = 500;
    unsigned long lastFallMs = 0;
    unsigned long lastDrawMs = 0;

    Preferences prefs;

    void LoadHighScore() // loading highest score
    {
        prefs.begin("tetris", false);                 // false = read and write
        highScore = prefs.getUInt("highestScore", 0); // 0 if nothing saved yet
        prefs.end();
    }

    void SaveHighScore() // saving highest score
    {
        prefs.begin("tetris", false);
        prefs.putUInt("highestScore", highScore);
        prefs.end();
    }

    bool CellOccupied(int type, int rot, int px, int py, int localX, int localY)
    {
        const int bitIndex = 15 - (localY * 4 + localX);
        const bool filled = ((PIECES[type][rot] >> bitIndex) & 1) != 0;
        if (!filled)
        {
            return false;
        }

        const int bx = px + localX;
        const int by = py + localY;

        if (bx < 0 || bx >= BOARD_COLS || by >= BOARD_ROWS)
        {
            return true;
        }
        if (by < 0)
        {
            return false;
        }

        return board[by][bx] != 0;
    }

    bool CanPlace(int type, int rot, int px, int py)
    {
        for (int y = 0; y < 4; y = y + 1)
        {
            for (int x = 0; x < 4; x = x + 1)
            {
                if (CellOccupied(type, rot, px, py, x, y))
                {
                    return false;
                }
            }
        }
        return true;
    }

    void SpawnPiece()
    {
        pieceType = random(0, PIECE_COUNT);
        rotation = 0;
        pieceX = (BOARD_COLS / 2) - 2;
        pieceY = -1;

        if (!CanPlace(pieceType, rotation, pieceX, pieceY))
        {
            gameOver = true;
            gameOverMs = millis();
            if (score > highScore)
            {
                highScore = score;
                SaveHighScore(); // only for a new record
            }
            GameOverSound(0);
        }
    }

    void LockPiece()
    {
        for (int y = 0; y < 4; y = y + 1)
        {
            for (int x = 0; x < 4; x = x + 1)
            {
                const int bitIndex = 15 - (y * 4 + x);
                if (((PIECES[pieceType][rotation] >> bitIndex) & 1) != 0)
                {
                    const int bx = pieceX + x;
                    const int by = pieceY + y;
                    if (by >= 0 && by < BOARD_ROWS && bx >= 0 && bx < BOARD_COLS)
                    {
                        board[by][bx] = static_cast<uint8_t>(pieceType + 1);
                    }
                }
            }
        }

        int clearedLines = 0;
        for (int y = BOARD_ROWS - 1; y >= 0; y = y - 1)
        {
            bool full = true;
            for (int x = 0; x < BOARD_COLS; x = x + 1)
            {
                if (board[y][x] == 0)
                {
                    full = false;
                    break;
                }
            }

            if (full)
            {
                clearedLines = clearedLines + 1;
                for (int row = y; row > 0; row = row - 1)
                {
                    for (int x = 0; x < BOARD_COLS; x = x + 1)
                    {
                        board[row][x] = board[row - 1][x];
                    }
                }
                for (int x = 0; x < BOARD_COLS; x = x + 1)
                {
                    board[0][x] = 0;
                }
                y = y + 1; // re-check shifted row
            }
        }

        if (clearedLines > 0)
        {
            score = score + static_cast<uint32_t>(clearedLines * clearedLines * 10);
            TetrisLineSound(0);
        }

        SpawnPiece();
    }

    void ApplyBufferedAction(unsigned long now)
    {
        if (bufferedAction == 0)
        {
            return;
        }

        if (now - bufferedActionMs > INPUT_BUFFER_MS)
        {
            bufferedAction = 0;
            return;
        }

        if (bufferedAction == 1)
        {
            if (CanPlace(pieceType, rotation, pieceX - 1, pieceY))
            {
                pieceX = pieceX - 1;
                TetrisMoveSound(0);
            }
        }
        else if (bufferedAction == 2)
        {
            if (CanPlace(pieceType, rotation, pieceX + 1, pieceY))
            {
                pieceX = pieceX + 1;
                TetrisMoveSound(0);
            }
        }
        else if (bufferedAction == 3 || bufferedAction == 4)
        {
            const int turn = (bufferedAction == 3) ? 1 : ROTATION_COUNT - 1; // right or left
            const int nextRot = (rotation + turn) % ROTATION_COUNT;
            if (CanPlace(pieceType, nextRot, pieceX, pieceY))
            {
                rotation = nextRot;
                TetrisRotateSound(0);
            }
        }

        bufferedAction = 0;
    }

    void StepGame(unsigned long now)
    {
        ApplyBufferedAction(now);

        if (gameOver)
        {
            return;
        }

        if (CanPlace(pieceType, rotation, pieceX, pieceY + 1))
        {
            pieceY = pieceY + 1;
        }
        else
        {
            LockPiece();
        }
    }
}

void ResetFallingBlocks()
{
    LoadHighScore();
    randomSeed(micros() ^ esp_random());

    for (int y = 0; y < BOARD_ROWS; y = y + 1)
    {
        for (int x = 0; x < BOARD_COLS; x = x + 1)
        {
            board[y][x] = 0;
        }
    }

    score = 0;
    gameOver = false;
    bufferedAction = 0;
    bufferedActionMs = 0;
    lastFallMs = millis();

    SpawnPiece();
}

ScreenState UpdateFallingBlocks(const InputFrame& input, bool& needsRedraw)
{
    if (gameOver)
    {
        if (millis() - gameOverMs < RESTART_DELAY_MS) // too early
        {
            return ScreenState::FALLINGBLOCKS;
        }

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
            ResetFallingBlocks();
            needsRedraw = true;
        }
        return ScreenState::FALLINGBLOCKS;
    }

    const unsigned long now = millis();

    if (input.justPressed[1][0]) // Left = move left
    {
        if (CanPlace(pieceType, rotation, pieceX - 1, pieceY))
        {
            pieceX = pieceX - 1;
            TetrisMoveSound(0);
            needsRedraw = true;
        }
        else
        {
            bufferedAction = 1;
            bufferedActionMs = now;
        }
    }
    else if (input.justPressed[0][1]) // Right = move right
    {
        if (CanPlace(pieceType, rotation, pieceX + 1, pieceY))
        {
            pieceX = pieceX + 1;
            TetrisMoveSound(0);
            needsRedraw = true;
        }
        else
        {
            bufferedAction = 2;
            bufferedActionMs = now;
        }
    }
    else if (input.justPressed[0][0]) // Up = rotate right
    {
        const int nextRot = (rotation + 1) % ROTATION_COUNT;
        if (CanPlace(pieceType, nextRot, pieceX, pieceY))
        {
            rotation = nextRot;
            TetrisRotateSound(0);
            needsRedraw = true;
        }
        else
        {
            bufferedAction = 3;
            bufferedActionMs = now;
        }
    }
    else if (input.justPressed[1][1]) // Down = rotate left
    {
        int nextRot = rotation - 1; // so we wont go to -1
        if (nextRot < 0) nextRot = 3;

        if (CanPlace(pieceType, nextRot, pieceX, pieceY))
        {
            rotation = nextRot;
            TetrisRotateSound(0);
            needsRedraw = true;
        }
        else
        {
            bufferedAction = 4;
            bufferedActionMs = now;
        }
    }

    if (now - lastFallMs >= FALL_MS)
    {
        lastFallMs = now;
        StepGame(now);
        needsRedraw = true;
    }

    if (now - lastDrawMs >= DRAW_MS) // redraw often
    {
        lastDrawMs = now;
        needsRedraw = true;
    }

    return ScreenState::FALLINGBLOCKS;
}

void DrawFallingBlocks(U8G2& u8g2, const InputFrame& input)
{
    (void)input;

    // Playfield frame
    u8g2.drawFrame(BOARD_LEFT - 1, PLAY_TOP - 1, BOARD_COLS * CELL_SIZE + 2, BOARD_ROWS * CELL_SIZE + 2);
    u8g2.drawHLine(0, GROUND_Y, SCREEN_WIDTH); // ground line

    // Locked blocks
    for (int y = 0; y < BOARD_ROWS; y = y + 1)
    {
        for (int x = 0; x < BOARD_COLS; x = x + 1)
        {
            if (board[y][x] != 0)
            {
                const int px = BOARD_LEFT + x * CELL_SIZE;
                const int py = PLAY_TOP + y * CELL_SIZE;
                u8g2.drawBox(px, py, CELL_SIZE, CELL_SIZE);
            }
        }
    }

    // Active piece
    if (!gameOver)
    {
        int fallPx = 0; // extra pixels on the way down
        if (CanPlace(pieceType, rotation, pieceX, pieceY + 1))
        {
            unsigned long elapsed = millis() - lastFallMs;
            if (elapsed >= FALL_MS) elapsed = FALL_MS - 1;
            fallPx = static_cast<int>(CELL_SIZE * elapsed / FALL_MS);
        }

        for (int y = 0; y < 4; y = y + 1)
        {
            for (int x = 0; x < 4; x = x + 1)
            {
                const int bitIndex = 15 - (y * 4 + x);
                if (((PIECES[pieceType][rotation] >> bitIndex) & 1) != 0)
                {
                    const int bx = pieceX + x;
                    const int by = pieceY + y;
                    if (by >= 0 && by < BOARD_ROWS && bx >= 0 && bx < BOARD_COLS)
                    {
                        const int px = BOARD_LEFT + bx * CELL_SIZE;
                        const int py = PLAY_TOP + by * CELL_SIZE + fallPx;
                        u8g2.drawBox(px, py, CELL_SIZE, CELL_SIZE);
                    }
                }
            }
        }
    }

    // Score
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
        DrawArrow(u8g2, 0, 57, ArrowDir::LEFT);
        DrawArrow(u8g2, 9, 57, ArrowDir::RIGHT);
        u8g2.drawStr(18, 63, "Move");

        DrawArrow(u8g2, 46, 57, ArrowDir::UP);
        u8g2.drawStr(55, 63, "RotR");

        DrawArrow(u8g2, 82, 57, ArrowDir::DOWN);
        u8g2.drawStr(91, 63, "RotL");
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

        u8g2.setDrawColor(0);
        u8g2.drawRBox(boxX, boxY, boxW, boxH, 3); // clear background
        u8g2.setDrawColor(1);
        u8g2.drawRFrame(boxX, boxY, boxW, boxH, 3);
        u8g2.drawStr(boxX + 7, boxY + 16, message);
    }
}
