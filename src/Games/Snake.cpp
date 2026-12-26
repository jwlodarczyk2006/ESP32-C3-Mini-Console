#include <Arduino.h>
#include <Preferences.h> // Saving in flash memory
#include "Snake.h"
#include "Screen.h"
#include "Sounds.h"

namespace
{
    enum class Dir { UP, DOWN, LEFT, RIGHT };

    // Grid and boundaries
    constexpr int CELL_SIZE = 4;
    constexpr int PLAY_TOP = 9;
    constexpr int GROUND_Y = 56;
    constexpr int GRID_COLS = SCREEN_WIDTH / CELL_SIZE;           // 32
    constexpr int GRID_ROWS = (GROUND_Y - PLAY_TOP) / CELL_SIZE; // 11
    constexpr int MAX_SNAKE = GRID_COLS * GRID_ROWS;
    constexpr int FOOD_EDGE_OFFSET_PX = 2; // minimum distance from playfield edges in pixels
    constexpr int FOOD_EDGE_OFFSET_CELLS = (FOOD_EDGE_OFFSET_PX + CELL_SIZE - 1) / CELL_SIZE;

    // Physics and timing
    constexpr unsigned long FRAME_MS = 140;           // one game step
    constexpr int MAX_QUEUE = 2;                      // remembered turns
    constexpr unsigned long DRAW_MS = 30;             // screen refresh

    struct Point
    {
        int x;
        int y;
    };

    // Game state
    Point snake[MAX_SNAKE];
    int snakeLength = 0;
    Dir dir = Dir::RIGHT;
    Dir dirQueue[MAX_QUEUE];   // turns waiting for the next steps
    int queued = 0;
    Point food = {0, 0};
    Point prevTail = {0, 0};   // tail position before the last step

    uint32_t score = 0;
    uint32_t highScore = 0;    // not cleared on reset
    bool gameOver = false;
    unsigned long gameOverMs = 0; // when the game ended
    constexpr unsigned long RESTART_DELAY_MS = 500;
    bool winGame = false;
    unsigned long lastFrameMs = 0;
    unsigned long lastDrawMs = 0;

    Preferences prefs;

    void LoadHighScore() // loading highest score
    {
        prefs.begin("snake", false);                  // false = read and write
        highScore = prefs.getUInt("highestScore", 0); // 0 if nothing saved yet
        prefs.end();
    }

    void SaveHighScore() // saving highest score
    {
        prefs.begin("snake", false);
        prefs.putUInt("highestScore", highScore);
        prefs.end();
    }

    bool IsOppositeDir(Dir a, Dir b)
    {
        if (a == Dir::UP && b == Dir::DOWN) return true;
        if (a == Dir::DOWN && b == Dir::UP) return true;
        if (a == Dir::LEFT && b == Dir::RIGHT) return true;
        if (a == Dir::RIGHT && b == Dir::LEFT) return true;
        return false;
    }

    void QueueDir(Dir candidate)
    {
        // compare with the last planned direction, not only the current one
        const Dir last = (queued > 0) ? dirQueue[queued - 1] : dir;

        if (candidate == last || IsOppositeDir(last, candidate) || queued >= MAX_QUEUE)
        {
            return;
        }

        dirQueue[queued] = candidate;
        queued = queued + 1;
        MoveSnakeSound(0); // play only on direction change
    }

    bool IsOnSnake(int x, int y)
    {
        for (int i = 0; i < snakeLength; i = i + 1)
        {
            if (snake[i].x == x && snake[i].y == y)
            {
                return true;
            }
        }
        return false;
    }

    void SpawnFood()
    {
        if (snakeLength >= MAX_SNAKE)
        {
            winGame = true;
            gameOver = true;
            gameOverMs = millis();
            return;
        }

        int minX = FOOD_EDGE_OFFSET_CELLS;
        int maxX = GRID_COLS - 1 - FOOD_EDGE_OFFSET_CELLS;
        int minY = FOOD_EDGE_OFFSET_CELLS;
        int maxY = GRID_ROWS - 1 - FOOD_EDGE_OFFSET_CELLS;

        // Fallback if playfield is too small for the requested offset
        if (minX > maxX)
        {
            minX = 0;
            maxX = GRID_COLS - 1;
        }
        if (minY > maxY)
        {
            minY = 0;
            maxY = GRID_ROWS - 1;
        }

        int x = 0;
        int y = 0;
        bool valid = false;

        while (!valid)
        {
            x = random(minX, maxX + 1);
            y = random(minY, maxY + 1);
            if (!IsOnSnake(x, y))
            {
                valid = true;
            }
        }

        food.x = x;
        food.y = y;
    }

    void FinishGame(bool won)
    {
        winGame = won;
        gameOver = true;
        gameOverMs = millis();

        if (score > highScore)
        {
            highScore = score;
            SaveHighScore(); // only for a new record
        }

        if (won)
        {
            WinSound(0);
        }
        else
        {
            GameOverSound(0); // 0 = natural length
        }
    }

    void StepGame()
    {
        // take one turn from the queue
        if (queued > 0)
        {
            dir = dirQueue[0];
            dirQueue[0] = dirQueue[1];
            queued = queued - 1;
        }

        Point head = snake[0];
        if (dir == Dir::UP)
        {
            head.y = head.y - 1;
        }
        else if (dir == Dir::DOWN)
        {
            head.y = head.y + 1;
        }
        else if (dir == Dir::LEFT)
        {
            head.x = head.x - 1;
        }
        else if (dir == Dir::RIGHT)
        {
            head.x = head.x + 1;
        }

        // Wall collision
        if (head.x < 0 || head.x >= GRID_COLS || head.y < 0 || head.y >= GRID_ROWS)
        {
            FinishGame(false);
            return;
        }

        const bool willEat = (head.x == food.x && head.y == food.y);
        const int checkLimit = willEat ? snakeLength : (snakeLength - 1);

        // Self collision
        for (int i = 0; i < checkLimit; i = i + 1)
        {
            if (snake[i].x == head.x && snake[i].y == head.y)
            {
                FinishGame(false);
                return;
            }
        }

        prevTail = snake[snakeLength - 1];

        if (willEat)
        {
            for (int i = snakeLength; i > 0; i = i - 1)
            {
                snake[i] = snake[i - 1];
            }
            snake[0] = head;
            snakeLength = snakeLength + 1;
            score = score + 1;

            SelectSound(0); // pickup sound
            SpawnFood();
            if (gameOver && winGame)
            {
                FinishGame(true);
            }
        }
        else
        {
            for (int i = snakeLength - 1; i > 0; i = i - 1)
            {
                snake[i] = snake[i - 1];
            }
            snake[0] = head;
        }
    }
}

void ResetSnake()
{
    LoadHighScore();
    randomSeed(micros() ^ esp_random());

    snakeLength = 3;
    const int startX = GRID_COLS / 2;
    const int startY = GRID_ROWS / 2;

    snake[0] = {startX, startY};
    snake[1] = {startX - 1, startY};
    snake[2] = {startX - 2, startY};
    prevTail = {startX - 3, startY};

    dir = Dir::RIGHT;
    queued = 0;
    score = 0;
    gameOver = false;
    winGame = false;
    lastFrameMs = millis();

    SpawnFood();
}

ScreenState UpdateSnake(const InputFrame& input, bool& needsRedraw)
{
    if (gameOver)
    {
        if (millis() - gameOverMs < RESTART_DELAY_MS) // too early
        {
            return ScreenState::SNAKE;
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
            ResetSnake();
            needsRedraw = true;
        }
        return ScreenState::SNAKE;
    }

    const unsigned long now = millis();

    // Remember turns until the snake can use them
    if (input.justPressed[0][0]) // Up
    {
        QueueDir(Dir::UP);
    }
    else if (input.justPressed[1][1]) // Down
    {
        QueueDir(Dir::DOWN);
    }
    else if (input.justPressed[1][0]) // Left
    {
        QueueDir(Dir::LEFT);
    }
    else if (input.justPressed[0][1]) // Right
    {
        QueueDir(Dir::RIGHT);
    }

    if (now - lastFrameMs >= FRAME_MS)
    {
        lastFrameMs = now;
        StepGame();
        needsRedraw = true;
    }

    if (now - lastDrawMs >= DRAW_MS) // redraw often
    {
        lastDrawMs = now;
        needsRedraw = true;
    }

    return ScreenState::SNAKE;
}

void DrawSnake(U8G2& u8g2, const InputFrame& input)
{
    (void)input;

    // Playfield border frame
    const int playHeight = GRID_ROWS * CELL_SIZE;
    u8g2.drawFrame(0, PLAY_TOP, GRID_COLS * CELL_SIZE, playHeight);

    u8g2.drawHLine(0, GROUND_Y, SCREEN_WIDTH); // ground line

    // Food
    const int foodPxX = food.x * CELL_SIZE;
    const int foodPxY = PLAY_TOP + food.y * CELL_SIZE;
    u8g2.drawFrame(foodPxX, foodPxY, CELL_SIZE, CELL_SIZE);
    u8g2.drawPixel(foodPxX + 1, foodPxY + 1);

    // how much of the step is done (0..FRAME_MS)
    unsigned long elapsed = millis() - lastFrameMs;
    if (elapsed > FRAME_MS || gameOver) elapsed = FRAME_MS;
    const int t = static_cast<int>(elapsed);
    const int step = static_cast<int>(FRAME_MS);

    // Snake segments (head is full cell, body is slightly inset)
    for (int i = 0; i < snakeLength; i = i + 1)
    {
        // every segment slides from its old cell to the new one
        const Point from = (i + 1 < snakeLength) ? snake[i + 1] : prevTail;
        const int pxX = from.x * CELL_SIZE + (snake[i].x - from.x) * CELL_SIZE * t / step;
        const int pxY = PLAY_TOP + from.y * CELL_SIZE + (snake[i].y - from.y) * CELL_SIZE * t / step;
        if (i == 0)
        {
            u8g2.drawBox(pxX, pxY, CELL_SIZE, CELL_SIZE);
        }
        else
        {
            u8g2.drawBox(pxX + 1, pxY + 1, CELL_SIZE - 2, CELL_SIZE - 2);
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
        DrawArrow(u8g2, 0, 57, ArrowDir::UP);
        DrawArrow(u8g2, 9, 57, ArrowDir::DOWN);
        DrawArrow(u8g2, 18, 57, ArrowDir::LEFT);
        DrawArrow(u8g2, 27, 57, ArrowDir::RIGHT);
        u8g2.drawStr(36, 63, "Move");
    }

    // Result box
    if (gameOver)
    {
        const char* message = winGame ? "YOU WIN!" : "GAME OVER";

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
