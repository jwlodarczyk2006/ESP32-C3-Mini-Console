// src/Cards.h
#pragma once

#include <Arduino.h>
#include <U8g2lib.h>

enum class Suit { SPADE, HEART, DIAMOND, CLUB };

enum class HandCategory
{
    HIGH_CARD, PAIR, TWO_PAIR, THREE_OF_A_KIND, STRAIGHT,
    FLUSH, FULL_HOUSE, FOUR_OF_A_KIND, STRAIGHT_FLUSH, ROYAL_FLUSH
};

constexpr int CARD_W = 24;
constexpr int CARD_H = 36;
constexpr int CARD_GAP = 2;

constexpr int DECK_SIZE = 52;
constexpr int MAX_HAND = 12; // you can get maximum 11 card in blackjack before hitting 21
constexpr int POKER_HAND = 5; // for poker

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

extern const char* const CATEGORY_NAMES[]; // poker hand names, indexed by HandCategory

// swapMark == true -> question marks instead of suit symbols. Works for poker
void DrawCard(U8G2& u8g2, int x, int y, Suit suit, const char* value, bool swapMark = false);

// swapMarks (optional) - array of flags, one per card. same as in DrawCard
void DrawHand(U8G2& u8g2, const Suit* suits, const char** values, int count, int y, const bool* swapMarks = nullptr);

// replaces the card in the given slot with a new card index, returns false if slot/index is invalid
bool ReplaceCardInHand(Hand& hand, int slot, int cardIndex);

int HandValue(const char** values, int count); // blackjack sum of the hand, aces count as 11 or 1

void ResetDeck(Deck& deck); // fills the deck with 52 unused cards

void ClearHand(Hand& hand); // removes all cards from the hand

int DealCard(Deck& deck); // draws random unused card from the deck, blocks it and returns its index (0-51), -1 if deck is empty

bool AddCardToHand(Hand& hand, int cardIndex); // puts the card with given index into the hand, returns false if hand is full or index is invalid

// Poker

int RankOf(const char* value); // card rank 2..14 (ace high)

long EvaluateHand(const Hand& hand, HandCategory& category); // comparable score of a 5-card hand (higher = better) and its category

int CountMarked(const bool* marked); // how many of the POKER_HAND flags are true

bool ReplaceNextMarked(Hand& hand, bool* marked, Deck& deck); // replaces first marked card with a new one from the deck, returns false if nothing is marked

int ChooseDealerDiscards(const Hand& hand, bool* marked); // dealer strategy: fills marked[] with cards to swap, returns how many
