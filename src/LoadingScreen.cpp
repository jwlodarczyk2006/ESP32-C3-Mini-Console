// src/LoadingScreen.cpp
#include <Arduino.h>
#include <stdlib.h>
#include <math.h>
#include "LoadingScreen.h"
#include "Screen.h"
#include "Sounds.h"

namespace
{
    constexpr int PARTICLE_COUNT = 64;                  // Animation Particles
    constexpr unsigned long PRE_EXPLOSION_MS = 2500;     // Before explosion time
    constexpr unsigned long EXPLOSION_DURATION_MS = 2500; // Explosion time
    constexpr unsigned long FRAME_INTERVAL_MS = 35;    // Update interval

    constexpr const char* TITLE_TEXT = "Pixel Desk";

    int textX = 0;
    int textY = 0;

    struct Particle // Animation Particle
    {
        float x;
        float y;
        float vx; // particle x axis speed
        float vy; // particle y axis speed
        bool active;
    };

    Particle* particles = nullptr;
    unsigned long phaseStartMs = 0;
    unsigned long lastFrameMs = 0;
    bool exploded = false;
    bool spawned = false;

    void AllocateParticles() // Allocating memory for particles
    {
        if (particles == nullptr)
        {
            particles = static_cast<Particle*>(malloc(sizeof(Particle) * PARTICLE_COUNT));
            if (particles != nullptr)
            {
                for (int i = 0; i < PARTICLE_COUNT; i = i + 1)
                {
                    particles[i].x = 0.0f;
                    particles[i].y = 0.0f;
                    particles[i].vx = 0.0f;
                    particles[i].vy = 0.0f;
                    particles[i].active = false;
                }
            }
        }
    }

    void SpawnParticles(int textWidth, int textHeight) 
    {
        if (particles == nullptr)
        {
            return;
        }

        int safeWidth = (textWidth > 0) ? textWidth : 64; // checking if width if proper
        float centerX = static_cast<float>(textX) + static_cast<float>(safeWidth) * 0.5f;
        float centerY = static_cast<float>(textY) - static_cast<float>(textHeight) * 0.5f;

        for (int i = 0; i < PARTICLE_COUNT; i = i + 1)
        {
            float px = static_cast<float>(textX) + static_cast<float>(random(0, safeWidth));
            float py = static_cast<float>(textY - textHeight) + static_cast<float>(random(0, textHeight));

            float dx = px - centerX;
            float dy = py - centerY;
            float len = sqrtf(dx * dx + dy * dy);
            if (len < 0.001f) // random speed for all particles
            {
                dx = static_cast<float>(random(-10, 11));
                dy = static_cast<float>(random(-10, 11));
                len = sqrtf(dx * dx + dy * dy);
                if (len < 0.001f)
                {
                    len = 1.0f;
                }
            }

            // Setting particle data
            float speed = static_cast<float>(random(35, 95)); 
            particles[i].x = px;
            particles[i].y = py;
            particles[i].vx = (dx / len) * speed + static_cast<float>(random(-15, 16));
            particles[i].vy = (dy / len) * speed - 20.0f;
            particles[i].active = true;
        }
    }

    void MoveParticles(float dt) // animating each particle
    {
        if (particles == nullptr)
        {
            return;
        }

        constexpr float gravity = 140.0f;

        for (int i = 0; i < PARTICLE_COUNT; i = i + 1)
        {
            if (!particles[i].active)
            {
                continue;
            }

            particles[i].vy = particles[i].vy + gravity * dt; // updating y axis speed
            particles[i].x = particles[i].x + particles[i].vx * dt; // updating position
            particles[i].y = particles[i].y + particles[i].vy * dt; // updating position

            if (particles[i].x < 0.0f || particles[i].x >= SCREEN_WIDTH || particles[i].y < 0.0f || particles[i].y >= SCREEN_HEIGHT) // checking if particle exit screen
            {
                particles[i].active = false;
            }
        }
    }
}

void FreeLoadingMemory() // Clearing particles heap
{
    StopSound();
    if (particles != nullptr)
    {
        free(particles);
        particles = nullptr;
    }
    exploded = false;
    spawned = false;
}

void ResetLoadingScreen() // reseting loading screen for new use
{
    unsigned long now = millis();
    phaseStartMs = now;
    lastFrameMs = now;
    exploded = false;
    spawned = false;
    randomSeed(now);
    AllocateParticles();
    //MainTheme(PRE_EXPLOSION_MS + EXPLOSION_DURATION_MS); // melody lasts as long as the whole loading screen
}

ScreenState UpdateLoadingScreen(const InputFrame& input, bool& needsRedraw)
{
    (void)input;

    unsigned long now = millis();

    if (!exploded)
    {
        if (now - phaseStartMs >= PRE_EXPLOSION_MS)
        {
            exploded = true;
            spawned = false;
            phaseStartMs = now;
            lastFrameMs = now;
            needsRedraw = true;
        }
        return ScreenState::LOADING;
    }

    if (now - phaseStartMs >= EXPLOSION_DURATION_MS)
    {
        needsRedraw = true;
        FreeLoadingMemory();
        return ScreenState::MENU;
    }

    if (now - lastFrameMs >= FRAME_INTERVAL_MS)
    {
        float dt = static_cast<float>(now - lastFrameMs) / 1000.0f; // delta time
        lastFrameMs = now;

        if (spawned)
        {
            MoveParticles(dt);
        }
        needsRedraw = true;
    }

    return ScreenState::LOADING;
}

void DrawLoadingScreen(U8G2& u8g2, const InputFrame& input)
{
    (void)input;

    u8g2.setFont(u8g2_font_ncenB14_tr); // bigger font for title
    int width = u8g2.getStrWidth(TITLE_TEXT);
    int height = u8g2.getAscent();
    if (height <= 0)
    {
        height = 10;
    }
    textX = (SCREEN_WIDTH - width) / 2;
    textY = (SCREEN_HEIGHT + height) / 2;

    if (!exploded) // Starting text
    {
        u8g2.drawStr(textX, textY, TITLE_TEXT);
        u8g2.setFont(u8g2_font_ncenB08_tr); // resetting font size 
        return;
    }

    if (!spawned) // explosion
    {
        SpawnParticles(width, height);
        spawned = true;
    }

    u8g2.setFont(u8g2_font_ncenB08_tr); // resetting font size 

    if (particles == nullptr)
    {
        return;
    }

    for (int i = 0; i < PARTICLE_COUNT; i = i + 1) // particles animation
    {
        if (!particles[i].active)
        {
            continue;
        }

        int ix = static_cast<int>(particles[i].x);
        int iy = static_cast<int>(particles[i].y);
        u8g2.drawBox(ix, iy, 2, 2);
    }
}