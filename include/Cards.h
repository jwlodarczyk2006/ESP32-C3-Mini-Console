// src/Cards.h
#pragma once

#include <Arduino.h>
#include <U8g2lib.h>

enum class Suit { SPADE, HEART, DIAMOND, CLUB };

constexpr int CARD_W = 24;
constexpr int CARD_H = 36;
constexpr int CARD_GAP = 2;

constexpr int DECK_SIZE = 52;
constexpr int MAX_HAND = 12; // you can get maximum 11 card in blackjack before hitting 21

struct Deck
{
    bool used[DECK_SIZE]; // true card is blocked
    int remaining;        // remaining card in deck
};

struct Hand
{
    Suit suits[MAX_HAND];
    const char* values[MAX_HAND];
    int count;
};

void DrawCard(U8G2& u8g2, int x, int y, Suit suit, const char* value); // drawing card with left top corner on x y 

void DrawHand(U8G2& u8g2, const Suit* suits, const char** values, int count, int y); // drawing cards in the middle on y height

int HandValue(const char** values, int count); // blackjack sum of the hand, aces count as 11 or 1

void ResetDeck(Deck& deck); // fills the deck with 52 unused cards

void ClearHand(Hand& hand); // removes all cards from the hand

int DealCard(Deck& deck); // draws random unused card from the deck, blocks it and returns its index (0-51), -1 if deck is empty

bool AddCardToHand(Hand& hand, int cardIndex); // puts the card with given index into the hand, returns false if hand is full or index is invalid