// src/Cards.cpp
#include "Cards.h"
#include <stdlib.h>

// XBM format, bit 0 = leftmost column
static const uint8_t SUIT_BITMAPS[5][7] PROGMEM = 
{
    { 0x08, 0x1C, 0x3E, 0x7F, 0x7F, 0x08, 0x1C }, // spade
    { 0x36, 0x7F, 0x7F, 0x7F, 0x3E, 0x1C, 0x08 }, // heart
    { 0x08, 0x1C, 0x3E, 0x7F, 0x3E, 0x1C, 0x08 }, // diamond
    { 0x1C, 0x1C, 0x7F, 0x7F, 0x6B, 0x08, 0x1C }, // club
    { 0x1C, 0x22, 0x20, 0x10, 0x08, 0x00, 0x08 }  // question mark (card marked for swap)
};

static constexpr int SYMBOL_QUESTION = 4; // index of the question mark in SUIT_BITMAPS

// card id = colour * 13 + value
static const char* RANKS[13] = { "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K" };

const char* const CATEGORY_NAMES[] =
{
    "High Card", "Pair", "Two Pair", "Trips", "Straight",
    "Flush", "Full House", "Quads", "Str. Flush", "Royal Flush"
};

static void DrawSuit(U8G2& u8g2, int x, int y, int symbol, int scale) // drawing card suit (or question mark)
{
    for (int row = 0; row < 7; row++)
    {
        uint8_t bits = pgm_read_byte(&SUIT_BITMAPS[symbol][row]);
        for (int col = 0; col < 7; col++)
        {
            if (bits & (1 << col))
            {
                u8g2.drawBox(x + col * scale, y + row * scale, scale, scale);
            }
        }
    }
}

void DrawCard(U8G2& u8g2, int x, int y, Suit suit, const char* value, bool swapMark)
{
    const int margin = 2;
    const int s = 7; // small symbol size
    const int symbol = swapMark ? SYMBOL_QUESTION : (int)suit;
    const char* shownValue = swapMark ? "?" : value; // marked card, can hide value as ? if needed

    u8g2.setDrawColor(0); // black background to hide cards behind
    u8g2.drawRBox(x, y, CARD_W, CARD_H, 2);

    u8g2.setDrawColor(1);
    u8g2.drawRFrame(x, y, CARD_W, CARD_H, 2);

    u8g2.setFont(u8g2_font_5x7_tr);

    u8g2.drawStr(x + margin, y + margin + 7, shownValue); // left top value

    int textW = u8g2.getStrWidth(value);
    u8g2.drawStr(x + CARD_W - margin - textW, y + CARD_H - margin, shownValue); // right down value

    DrawSuit(u8g2, x + CARD_W - margin - s, y + margin, symbol, 1); // right top symbol

    DrawSuit(u8g2, x + margin, y + CARD_H - margin - s, symbol, 1); // left down symbol

    DrawSuit(u8g2, x + (CARD_W - 14) / 2, y + (CARD_H - 14) / 2, symbol, 2); // big symbol in the middle
}

void DrawHand(U8G2& u8g2, const Suit* suits, const char** values, int count, int y, const bool* swapMarks) // drawing whole hand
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
        DrawCard(u8g2, i * step, y, suits[i], values[i], swapMarks != nullptr && swapMarks[i]);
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

bool ReplaceCardInHand(Hand& hand, int slot, int cardIndex) // replaces the card in the given slot
{
    if (slot < 0 || slot >= hand.count || cardIndex < 0 || cardIndex >= DECK_SIZE)
        return false;

    hand.suits[slot] = (Suit)(cardIndex / 13);
    hand.values[slot] = RANKS[cardIndex % 13];

    return true;
}


// ---------- poker logic ----------

int RankOf(const char* value) // 2..14 (ace high)
{
    switch (value[0])
    {
    case 'A': return 14;
    case 'K': return 13;
    case 'Q': return 12;
    case 'J': return 11;
    default:  return atoi(value); // "2".."10"
    }
}

long EvaluateHand(const Hand& hand, HandCategory& category) // returns value of hand int long to compare who wins
{
    int counts[15] = { 0 };
    bool flush = true;

    for (int i = 0; i < hand.count; i++)
    {
        counts[RankOf(hand.values[i])]++;

        if (hand.suits[i] != hand.suits[0])
        {
            flush = false;
        }
    }

    // ranks ordered by group size first, then by rank (e.g. K K 7 7 3 for two pair)
    int ordered[POKER_HAND] = { 0 };
    int groups[5] = { 0 }; // groups[k] = how many ranks appear exactly k times
    int n = 0;

    for (int size = 4; size >= 1; size--)
    {
        for (int rank = 14; rank >= 2; rank--)
        {
            if (counts[rank] == size)
            {
                groups[size]++;

                for (int k = 0; k < size && n < POKER_HAND; k++)
                {
                    ordered[n++] = rank;
                }
            }
        }
    }

    bool straight = false;

    if (groups[1] == POKER_HAND)
    {
        if (ordered[0] - ordered[4] == 4)
        {
            straight = true;
        }
        else if (ordered[0] == 14 && ordered[1] == 5 && ordered[4] == 2) // wheel: A 2 3 4 5
        {
            straight = true;
            ordered[0] = 5; ordered[1] = 4; ordered[2] = 3; ordered[3] = 2; ordered[4] = 1; // ace counts as 1
        }
    }

    if (straight && flush)
    {
        category = (ordered[0] == 14) ? HandCategory::ROYAL_FLUSH : HandCategory::STRAIGHT_FLUSH;
    }
    else if (groups[4] == 1)
    {
        category = HandCategory::FOUR_OF_A_KIND;
    }
    else if (groups[3] == 1 && groups[2] == 1)
    {
        category = HandCategory::FULL_HOUSE;
    }
    else if (flush)
    {
        category = HandCategory::FLUSH;
    }
    else if (straight)
    {
        category = HandCategory::STRAIGHT;
    }
    else if (groups[3] == 1)
    {
        category = HandCategory::THREE_OF_A_KIND;
    }
    else if (groups[2] == 2)
    {
        category = HandCategory::TWO_PAIR;
    }
    else if (groups[2] == 1)
    {
        category = HandCategory::PAIR;
    }
    else
    {
        category = HandCategory::HIGH_CARD;
    }

    // score = category, then tie-break ranks as base-15 digits
    long score = static_cast<long>(category);

    for (int i = 0; i < POKER_HAND; i++)
    {
        score = score * 15 + ordered[i];
    }

    return score;
}

int CountMarked(const bool* marked)
{
    int total = 0;

    for (int i = 0; i < POKER_HAND; i++)
    {
        if (marked[i])
        {
            total++;
        }
    }

    return total;
}

// replaces first marked card with a new one, returns false if nothing is left to replace
bool ReplaceNextMarked(Hand& hand, bool* marked, Deck& deck)
{
    for (int i = 0; i < hand.count; i++)
    {
        if (!marked[i])
            continue;

        marked[i] = false;
        ReplaceCardInHand(hand, i, DealCard(deck));
        return true;
    }

    return false;
}

// simple dealer strategy: keep pairs/trips, else keep 4-card flush, else keep only A and K
int ChooseDealerDiscards(const Hand& hand, bool* marked) // fills marked[] with cards to swap, returns how many
{
    int rankCount[15] = { 0 };
    int suitCount[4] = { 0 };

    for (int i = 0; i < hand.count; i++)
    {
        rankCount[RankOf(hand.values[i])]++;
        suitCount[(int)hand.suits[i]]++;
    }

    HandCategory category;
    EvaluateHand(hand, category);

    for (int i = 0; i < POKER_HAND; i++)
    {
        marked[i] = false;
    }

    if (category >= HandCategory::STRAIGHT) // already strong, keep everything
    {
        return 0;
    }

    bool hasPair = false;
    for (int r = 2; r <= 14; r++)
    {
        if (rankCount[r] >= 2)
        {
            hasPair = true;
        }
    }

    int flushSuit = -1;
    for (int s = 0; s < 4; s++)
    {
        if (suitCount[s] == 4)
        {
            flushSuit = s;
        }
    }

    for (int i = 0; i < hand.count; i++)
    {
        const int rank = RankOf(hand.values[i]);
        bool keep;

        if (hasPair)
        {
            keep = rankCount[rank] >= 2;
        }
        else if (flushSuit >= 0)
        {
            keep = (int)hand.suits[i] == flushSuit;
        }
        else
        {
            keep = rank >= 13; // A or K
        }

        marked[i] = !keep;
    }

    return CountMarked(marked);
}
