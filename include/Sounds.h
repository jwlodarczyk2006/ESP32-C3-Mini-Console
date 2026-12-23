// src/Sounds.h
#pragma once

#include <Arduino.h>

// Non-blocking sound system for a passive buzzer.
// Call InitializeSounds() once in setup() and UpdateSounds() on every loop().
//
// Every sound function takes an optional durationMs:
//   0 (default) = play with natural length,
//   > 0         = stretch / squeeze the whole melody to last exactly that long.

void InitializeSounds();
void UpdateSounds();

void StopSound();
bool IsSoundPlaying();

void SetSoundEnabled(bool enabled); // mute / unmute everything
void SetSoundVolume(int percent);   // 1..50 (50 = loudest the buzzer can do)

// Melodies
void MainTheme(unsigned long durationMs = 0);      // loading screen melody

// Effects
void MoveSound(unsigned long durationMs = 0);      // menu cursor move
void SelectSound(unsigned long durationMs = 0);    // menu confirm

void CardSound(unsigned long durationMs = 0);      // card dealt / drawn
void WinSound(unsigned long durationMs = 0);
void LoseSound(unsigned long durationMs = 0);
void TieSound(unsigned long durationMs = 0);

void JumpSound(unsigned long durationMs = 0);      // T-Rex jump

void MoveSnakeSound(unsigned long durationMs = 0); 
void EatSound(unsigned long durationMs = 0); 

void TetrisMoveSound(unsigned long durationMs = 0);
void TetrisRotateSound(unsigned long durationMs = 0);
void TetrisDropSound(unsigned long durationMs = 0);
void TetrisLineSound(unsigned long durationMs = 0);

void GameOverSound(unsigned long durationMs = 0);  // T-Rex crash