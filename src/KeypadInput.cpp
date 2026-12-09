#include "KeypadInput.h" // Input

namespace
{
    constexpr int ROW_PINS[NUM_ROWS] = {0, 1};
    constexpr int COL_PINS[NUM_COLS] = {2, 3};
    constexpr unsigned long DEBOUNCE_MS = 25;

    bool stableState[NUM_ROWS][NUM_COLS] = 
    {
        {false, false},
        {false, false}
    };

    bool lastRaw[NUM_ROWS][NUM_COLS] =
     {
        {false, false},
        {false, false}
    };

    unsigned long lastChangeMs[NUM_ROWS][NUM_COLS] = 
    {
        {0, 0},
        {0, 0}
    };

    int lastRowPin = -1;
    int lastColPin = -1;
}

void InitializeKeypad()
{
    for (int r = 0; r < NUM_ROWS; r = r + 1)
    {
        pinMode(ROW_PINS[r], INPUT_PULLUP);
    }

    for (int c = 0; c < NUM_COLS; c = c + 1)
    {
        pinMode(COL_PINS[c], INPUT_PULLUP);
    }
}

void UpdateKeypad(InputFrame& frame)
{
    unsigned long now = millis();
    frame.changed = false;

    for (int r = 0; r < NUM_ROWS; r = r + 1) // Resetting all inputs
    {
        for (int c = 0; c < NUM_COLS; c = c + 1)
        {
            frame.justPressed[r][c] = false;
        }
    }

    for (int r = 0; r < NUM_ROWS; r = r + 1) // Reading Input from all pins
    {
        pinMode(ROW_PINS[r], OUTPUT);
        digitalWrite(ROW_PINS[r], LOW);
        delayMicroseconds(10);

        for (int c = 0; c < NUM_COLS; c = c + 1)
        {
            bool raw = (digitalRead(COL_PINS[c]) == LOW);

            if (raw != lastRaw[r][c])
            {
                lastRaw[r][c] = raw;
                lastChangeMs[r][c] = now;
            }

            if ((now - lastChangeMs[r][c]) >= DEBOUNCE_MS) // checking if we can change
            {
                if (raw != stableState[r][c])
                {
                    bool prev = stableState[r][c];
                    stableState[r][c] = raw;
                    frame.changed = true;

                    if (!prev && raw)
                    {
                        frame.justPressed[r][c] = true;
                        lastRowPin = ROW_PINS[r];
                        lastColPin = COL_PINS[c];
                    }
                }
            }
        }

        pinMode(ROW_PINS[r], INPUT_PULLUP);
    }

    for (int r = 0; r < NUM_ROWS; r = r + 1) // Setting frame input to read them in different parts
    {
        for (int c = 0; c < NUM_COLS; c = c + 1)
        {
            frame.pressed[r][c] = stableState[r][c];
        }
    }

    frame.lastRowPin = lastRowPin;
    frame.lastColPin = lastColPin;
}