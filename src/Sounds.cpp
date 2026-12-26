// src/Sounds.cpp
#include <Arduino.h>
#include <stdint.h>
#include "Sounds.h"

namespace
{
    constexpr int BUZZER_PIN = 4;
    constexpr int BUZZER_CHANNEL = 0;     // used only by ESP32 core 2.x
    constexpr int BUZZER_RESOLUTION = 8;  // PWM bits

    int volumePercent = 1;                // 1..50, 50 = loudest
    bool soundEnabled = true;
    bool buzzerReady = false;

    // Note frequencies (Hz), 0 = rest
    constexpr uint16_t N_REST = 0;
    constexpr uint16_t N_C4 = 262, N_DS4 = 311, N_E4 = 330, N_F4 = 349, N_G4 = 392;
    constexpr uint16_t N_GS4 = 415, N_A4 = 440, N_B4 = 494;
    constexpr uint16_t N_C5 = 523, N_D5 = 587, N_E5 = 659, N_F5 = 698, N_G5 = 784;
    constexpr uint16_t N_A5 = 880, N_B5 = 988;
    constexpr uint16_t N_C6 = 1047, N_E6 = 1319, N_G6 = 1568;

    struct Note
    {
        uint16_t freq; // Hz, 0 = rest
        uint16_t ms;   // natural length
    };
    
    // MELODIES

    const Note MAIN_THEME[] =
    {
        {N_C5, 150}, {N_E5, 150}, {N_G5, 150}, {N_C6, 300}, {N_REST, 60},
        {N_G5, 150}, {N_C6, 150}, {N_E6, 300}, {N_REST, 60},
        {N_F5, 150}, {N_A5, 150}, {N_C6, 150}, {N_A5, 300}, {N_REST, 60},
        {N_G5, 150}, {N_E5, 150}, {N_D5, 150}, {N_G5, 300}, {N_REST, 60},
        {N_C5, 150}, {N_E5, 150}, {N_G5, 150}, {N_C6, 700}
    };

    const Note MOVE_SND[]      = { {N_A5, 35} };
    const Note SELECT_SND[]    = { {N_C5, 50}, {N_G5, 70} };

    const Note CARD_SND[]      = { {N_D5, 50}, {N_G5, 70} };
    const Note WIN_SND[]       = { {N_C5, 100}, {N_E5, 100}, {N_G5, 100}, {N_C6, 100}, {N_E6, 350} };
    const Note LOSE_SND[]      = { {N_A4, 150}, {N_GS4, 150}, {N_G4, 150}, {N_F4, 500} };
    const Note TIE_SND[]       = { {N_C5, 150}, {N_REST, 50}, {N_C5, 150} };

    const Note JUMP_SND[]      = { {N_C5, 50}, {N_G5, 70} };

    const Note MOVE_SNAKE_SND[]= { {N_C5, 50}, {N_G5, 70} };
    const Note EAT_SND[]       = { {N_C6, 35}, {N_E6, 55} };

    const Note TETRIS_MOVE_SND[]      = { {N_G4, 25} };
    const Note TETRIS_ROTATE_SND[]    = { {N_D5, 35}, {N_A5, 35} };
    const Note TETRIS_LINE_SND[]      = { {N_E5, 70}, {N_G5, 70}, {N_C6, 140} };
    const Note TETRIS_GAME_OVER_SND[] = { {N_E4, 150}, {N_DS4, 150}, {N_D5, 150}, {N_C4, 450} };

    const Note ALIEN_EAT_SND[]    = { {N_B5, 25}, {N_E6, 25} };

    const Note ALIEN_POWER_SND[]  = { {N_E5, 40}, {N_A5, 40} };

    const Note GAME_OVER_SND[] = { {N_A4, 150}, {N_GS4, 150}, {N_G4, 150}, {N_F4, 500} };
    
    // PLAYER STATE

    struct Sequence
    {
        const Note* notes;
        int count;
        int index;
        bool playing;
        bool gapDone;               // true after the short silence at the end of a note
        uint32_t naturalTotal;      // sum of natural note lengths
        uint32_t naturalDone;       // natural length of notes started so far
        unsigned long totalMs;      // requested total length
        unsigned long startMs;
        unsigned long noteStartMs;
        unsigned long noteEndMs;
    };

    Sequence seq = { nullptr, 0, 0, false, false, 0, 0, 0, 0, 0, 0 };

    // BUZZER DRIVER

    uint32_t BuzzerDuty()
    {
        int pct = volumePercent;
        if (pct < 1) pct = 1;
        if (pct > 50) pct = 50;
        return (static_cast<uint32_t>(255) * static_cast<uint32_t>(pct)) / 100;
    }

    void BuzzerInit()
    {
        if (buzzerReady) return;
        ledcAttach(BUZZER_PIN, 1000, BUZZER_RESOLUTION);
        ledcWrite(BUZZER_PIN, 0);
        buzzerReady = true;
    }

    void BuzzerOff()
    {
        if (!buzzerReady) return;
        ledcWrite(BUZZER_PIN, 0);
    }

    void BuzzerTone(uint16_t freq)
    {
        if (freq == 0) { BuzzerOff(); return; }
        ledcChangeFrequency(BUZZER_PIN, freq, BUZZER_RESOLUTION);
        ledcWrite(BUZZER_PIN, BuzzerDuty());
    }
    

    unsigned long NoteEndTime(uint32_t naturalDone) // scaled end of a note, measured from startMs
    {
        const uint64_t scaled = static_cast<uint64_t>(naturalDone) * static_cast<uint64_t>(seq.totalMs) / seq.naturalTotal;
        return seq.startMs + static_cast<unsigned long>(scaled);
    }

    template <size_t N>
    void StartSequence(const Note (&notes)[N], unsigned long durationMs)
    {
        if (!soundEnabled)
        {
            return;
        }

        BuzzerInit();
        BuzzerOff();

        uint32_t natural = 0;
        for (size_t i = 0; i < N; i = i + 1)
        {
            natural = natural + notes[i].ms;
        }
        if (natural == 0)
        {
            return;
        }

        seq.notes = notes;
        seq.count = static_cast<int>(N);
        seq.index = 0;
        seq.naturalTotal = natural;
        seq.totalMs = (durationMs > 0) ? durationMs : natural;
        seq.startMs = millis();
        seq.naturalDone = notes[0].ms;
        seq.noteStartMs = seq.startMs;
        seq.noteEndMs = NoteEndTime(seq.naturalDone);
        seq.gapDone = false;
        seq.playing = true;

        BuzzerTone(notes[0].freq);
    }
}

void InitializeSounds()
{
    BuzzerInit();
    BuzzerOff();
}

void UpdateSounds()
{
    if (!seq.playing)
    {
        return;
    }

    const unsigned long now = millis();

    if (now >= seq.noteEndMs) // current note finished, go to the next one
    {
        seq.index = seq.index + 1;
        if (seq.index >= seq.count)
        {
            StopSound();
            return;
        }

        seq.noteStartMs = seq.noteEndMs; // keeps the total length exact, no drift
        seq.naturalDone = seq.naturalDone + seq.notes[seq.index].ms;
        seq.noteEndMs = NoteEndTime(seq.naturalDone);
        seq.gapDone = false;
        BuzzerTone(seq.notes[seq.index].freq);
    }
    else if (!seq.gapDone && seq.notes[seq.index].freq > 0) // short silence at the end, so equal notes do not blend
    {
        const unsigned long noteLen = seq.noteEndMs - seq.noteStartMs;
        if (now - seq.noteStartMs >= (noteLen * 85) / 100)
        {
            BuzzerOff();
            seq.gapDone = true;
        }
    }
}

void StopSound()
{
    seq.playing = false;
    BuzzerOff();
}

bool IsSoundPlaying()
{
    return seq.playing;
}

void SetSoundEnabled(bool enabled)
{
    soundEnabled = enabled;
    if (!enabled)
    {
        StopSound();
    }
}

void SetSoundVolume(int percent)
{
    if (percent < 1) percent = 1;
    if (percent > 50) percent = 50;
    volumePercent = percent;
}

void MainTheme(unsigned long durationMs)     { StartSequence(MAIN_THEME, durationMs); }
void MoveSound(unsigned long durationMs)     { StartSequence(MOVE_SND, durationMs); }
void SelectSound(unsigned long durationMs)   { StartSequence(SELECT_SND, durationMs); }

void CardSound(unsigned long durationMs)     { StartSequence(CARD_SND, durationMs); }
void WinSound(unsigned long durationMs)      { StartSequence(WIN_SND, durationMs); }
void LoseSound(unsigned long durationMs)     { StartSequence(LOSE_SND, durationMs); }
void TieSound(unsigned long durationMs)      { StartSequence(TIE_SND, durationMs); }

void JumpSound(unsigned long durationMs)     { StartSequence(JUMP_SND, durationMs); }

void MoveSnakeSound(unsigned long durationMs){ StartSequence(MOVE_SNAKE_SND, durationMs); }
void EatSound(unsigned long durationMs)      { StartSequence(EAT_SND, durationMs); }

void TetrisMoveSound(unsigned long durationMs)     { StartSequence(TETRIS_MOVE_SND, durationMs); }
void TetrisRotateSound(unsigned long durationMs)   { StartSequence(TETRIS_ROTATE_SND, durationMs); }
void TetrisLineSound(unsigned long durationMs)     { StartSequence(TETRIS_LINE_SND, durationMs); }

void AlienEatSound(unsigned long durationMs)    { StartSequence(ALIEN_EAT_SND, durationMs); }

void AlienPowerSound(unsigned long durationMs)  { StartSequence(ALIEN_POWER_SND, durationMs); }

void GameOverSound(unsigned long durationMs) { StartSequence(GAME_OVER_SND, durationMs); }
