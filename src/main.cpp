#include <Arduino.h>
#include "AppState.h"
#include "KeypadInput.h"
#include "Screen.h"
#include "LoadingScreen.h"
#include "Sounds.h"
namespace
{
    ScreenState activeScreen = ScreenState::LOADING;
    InputFrame inputFrame;
}

void setup()
{
    // Initialization of sound file
    InitializeSounds();

    Serial.begin(115200);
    delay(1000);

    InitializeKeypad();
    InitializeDisplay();

    ResetLoadingScreen();

    DrawScreen(activeScreen, inputFrame);
}

void loop()
{
    UpdateSounds(); // Update playing sound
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