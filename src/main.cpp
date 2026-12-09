#include <Arduino.h>
#include "AppState.h"
#include "KeypadInput.h"
#include "Screen.h"
#include "LoadingScreen.h"

namespace
{
    ScreenState activeScreen = ScreenState::LOADING;
    InputFrame inputFrame;
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    InitializeKeypad();
    InitializeDisplay();

    ResetLoadingScreen();

    DrawScreen(activeScreen, inputFrame);
}

void loop()
{
    UpdateKeypad(inputFrame);

    bool needsRedraw = false;
    ScreenState nextScreen = UpdateScreen(activeScreen, inputFrame, needsRedraw);

    if (nextScreen != activeScreen)
    {
        activeScreen = nextScreen;
        needsRedraw = true;
    }

    if (needsRedraw)
    {
        DrawScreen(activeScreen, inputFrame);
    }
}