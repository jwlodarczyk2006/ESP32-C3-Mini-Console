#pragma once
#include <Arduino.h>

constexpr int NUM_ROWS = 2;
constexpr int NUM_COLS = 2;

enum class ScreenState
{
    LOADING,
    MENU,
    TREXRUN,
    BLACKJACK,
    POKER,
    SNAKE,
    TETRIS,
    ALIENMAZE,
};

struct InputFrame
{
    bool pressed[NUM_ROWS][NUM_COLS];     // Buttons being pressed
    bool justPressed[NUM_ROWS][NUM_COLS]; // Button pressed right now
    bool changed;                         // if anything has changed in app
    int lastRowPin;                         
    int lastColPin;
};