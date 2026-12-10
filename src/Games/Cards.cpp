// src/Cards.cpp
#include "Cards.h"
#include <stdlib.h>

// XBM format
static const uint8_t SUIT_BITMAPS[4][7] PROGMEM = 
{
    { 0x08, 0x1C, 0x3E, 0x7F, 0x7F, 0x08, 0x1C }, // spade
    { 0x36, 0x7F, 0x7F, 0x7F, 0x3E, 0x1C, 0x08 }, // heart
    { 0x08, 0x1C, 0x3E, 0x7F, 0x3E, 0x1C, 0x08 }, // diamond
    { 0x1C, 0x1C, 0x7F, 0x7F, 0x6B, 0x08, 0x1C }  // club
};

// card id = colour * 13 + value
static const char* RANKS[13] = { "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K" };

static void DrawSuit(U8G2& u8g2, int x, int y, Suit suit, int scale) // drawing card suit
{
    for (int row = 0; row < 7; row++)
    {
        uint8_t bits = pgm_read_byte(&SUIT_BITMAPS[(int)suit][row]);
        for (int col = 0; col < 7; col++)
        {
            if (bits & (1 << col))
            {
                u8g2.drawBox(x + col * scale, y + row * scale, scale, scale);
            }
        }
    }
}

void DrawCard(U8G2& u8g2, int x, int y, Suit suit, const char* value)
{
    const int margin = 2;
    const int s = 7; // small symbol size

    u8g2.setDrawColor(0); // black background to hide cards behind
    u8g2.drawRBox(x, y, CARD_W, CARD_H, 2);

    u8g2.setDrawColor(1);
    u8g2.drawRFrame(x, y, CARD_W, CARD_H, 2);

    u8g2.setFont(u8g2_font_5x7_tr);

    u8g2.drawStr(x + margin, y + margin + 7, value); // left top value

    int textW = u8g2.getStrWidth(value);
    u8g2.drawStr(x + CARD_W - margin - textW, y + CARD_H - margin, value); // right down value

    DrawSuit(u8g2, x + CARD_W - margin - s, y + margin, suit, 1); // right top value

    DrawSuit(u8g2, x + margin, y + CARD_H - margin - s, suit, 1); // left down value

    DrawSuit(u8g2, x + (CARD_W - 14) / 2, y + (CARD_H - 14) / 2, suit, 2); // big suit in the middle
}

void DrawHand(U8G2& u8g2, const Suit* suits, const char** values, int count, int y) // drawing whole hand
{
    if (count <= 0) 
        return;

    int step = CARD_W + CARD_GAP;

    if (count > 1 && (count - 1) * step + CARD_W > 128) // if player have more than 5 cards, cards are drew into
    {
        step = (128 - CARD_W) / (count - 1);
    }

    for (int i = 0; i < count; i++)
    {
        DrawCard(u8g2, i * step, y, suits[i], values[i]);
    }
}

int HandValue(const char** values, int count)
{
    int total = 0;
    int softAces = 0; // number ases counted as 11

    for (int i = 0; i < count; i++)
    {
        const char c = values[i][0];

        if (c == 'A')
        {
            total += 11;
            softAces++;
        }
        else if (c == 'K' || c == 'Q' || c == 'J' || c == 'T')
        {
            total += 10;
        }
        else
        {
            total += atoi(values[i]); // "2".."10"
        }
    }

    while (total > 21 && softAces > 0) // after more than 21 each ass counts as 1
    {
        total -= 10;
        softAces--;
    }

    return total;
}

void ResetDeck(Deck& deck)
{
    for (int i = 0; i < DECK_SIZE; i++)
        deck.used[i] = false;
    
    deck.remaining = DECK_SIZE;
}

void ClearHand(Hand& hand)
{
    hand.count = 0;
}

int DealCard(Deck& deck)
{
    if (deck.remaining <= 0) 
        return -1;

    int pick = random(deck.remaining); // random card from max all remaining cards in deck

    for (int id = 0; id < DECK_SIZE; id++)
    {
        if (deck.used[id]) // card is blocked
            continue;

        if (pick == 0)
        {
            deck.used[id] = true;
            deck.remaining--;
            return id;
        }

        pick--;
    }

    return -1;
}

bool AddCardToHand(Hand& hand, int cardIndex) // adds card to hand
{
    if (cardIndex < 0 || cardIndex >= DECK_SIZE || hand.count >= MAX_HAND) 
        return false;

    hand.suits[hand.count] = (Suit)(cardIndex / 13);
    hand.values[hand.count] = RANKS[cardIndex % 13];
    hand.count++;

    return true;
}