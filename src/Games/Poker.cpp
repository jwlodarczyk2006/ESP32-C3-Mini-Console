#include <stdlib.h>
#include "Poker.h"
#include "Cards.h"
#include "Screen.h"
#include "Sounds.h"

namespace
{
    enum class Phase { DEALING, PLAYER_TURN, PLAYER_REPLACING, PLAYER_REVIEW, DEALER_INTRO, DEALER_TURN, RESULT };
    enum class Outcome { PLAYER_WIN, DEALER_WIN, PUSH };

    constexpr int MIN_SWAP = 0; // minimum cards to swap (0 = player can keep all cards, set 1 to force a swap)

    constexpr unsigned long DEAL_DELAY_MS = 500;
    constexpr unsigned long REPLACE_DELAY_MS = 1500;
    constexpr unsigned long PLAYER_REVIEW_DELAY_MS = 3000; // time to look at the new hand (only if player swapped something)
    constexpr unsigned long DEALER_REVEAL_DELAY_MS = 1500; // time between revealing consecutive dealer cards
    constexpr unsigned long DEALER_INTRO_DELAY_MS = 1000;
    constexpr unsigned long RESULT_DELAY_MS = 2500;

    constexpr int CARDS_Y = 9;
    constexpr int ARROW_Y = 57;

    Phase phase = Phase::DEALING;
    Outcome outcome = Outcome::PUSH;
    unsigned long phaseStart = 0;
    int dealStep = 0;
    bool resultShown = false;

    Hand playerHand;
    Hand dealerHand;
    Deck deck;

    bool playerMarked[POKER_HAND]; // true = card will be swapped
    bool dealerMarked[POKER_HAND];
    int cursor = 0;                // selected card of the player
    int dealerSwapCount = 0;
    int dealerRevealed = 0;        // how many dealer cards (from the left) are already revealed

    HandCategory playerCategory = HandCategory::HIGH_CARD;
    HandCategory dealerCategory = HandCategory::HIGH_CARD;

    bool Elapsed(unsigned long ms)
    {
        return millis() - phaseStart >= ms;
    }

    void StartDealerTurn()
    {
        dealerSwapCount = ChooseDealerDiscards(dealerHand, dealerMarked);
        dealerRevealed = 0;
        phase = Phase::DEALER_INTRO;
        phaseStart = millis();
    }

    void FinishRound()
    {
        const long playerScore = EvaluateHand(playerHand, playerCategory);
        const long dealerScore = EvaluateHand(dealerHand, dealerCategory);

        if (playerScore > dealerScore)
        {
            outcome = Outcome::PLAYER_WIN;
        }
        else if (playerScore < dealerScore)
        {
            outcome = Outcome::DEALER_WIN;
        }
        else
        {
            outcome = Outcome::PUSH;
        }

        resultShown = false;
        phase = Phase::RESULT;
        phaseStart = millis();
    }
}

void ResetLevel3()
{
    randomSeed(micros() ^ esp_random());

    ResetDeck(deck);
    ClearHand(playerHand);
    ClearHand(dealerHand);

    for (int i = 0; i < POKER_HAND; i++)
    {
        playerMarked[i] = false;
        dealerMarked[i] = false;
    }

    cursor = 0;
    dealerSwapCount = 0;
    dealerRevealed = 0;
    playerCategory = HandCategory::HIGH_CARD;
    dealerCategory = HandCategory::HIGH_CARD;
    resultShown = false;

    dealStep = 0;
    phase = Phase::DEALING;
    phaseStart = millis();
}

ScreenState UpdateLevel3(const InputFrame& input, bool& needsRedraw)
{
    switch (phase)
    {

    case Phase::DEALING:
        if (Elapsed(DEAL_DELAY_MS))
        {
            if (dealStep % 2 == 0)
            {
                AddCardToHand(playerHand, DealCard(deck));
            }
            else
            {
                AddCardToHand(dealerHand, DealCard(deck));
            }
            CardSound(0);

            dealStep++;
            phaseStart = millis();
            needsRedraw = true;

            if (dealStep >= POKER_HAND * 2) // both have 5 cards
            {
                EvaluateHand(playerHand, playerCategory);
                        cursor = 0;
                phase = Phase::PLAYER_TURN;
            }
        }
        break;

    case Phase::PLAYER_TURN:
        if (input.justPressed[1][0]) // Left - move cursor
        {
            cursor = (cursor + POKER_HAND - 1) % POKER_HAND;
            MoveSound(0);
            needsRedraw = true;
        }
        else if (input.justPressed[0][1]) // Right - move cursor
        {
            cursor = (cursor + 1) % POKER_HAND;
            MoveSound(0);
            needsRedraw = true;
        }
        else if (input.justPressed[0][0]) // Up - mark / unmark card for swap
        {
            playerMarked[cursor] = !playerMarked[cursor];
            SelectSound(0);
            needsRedraw = true;
        }
        else if (input.justPressed[1][1]) // Down - confirm
        {
            if (CountMarked(playerMarked) >= MIN_SWAP)
            {
                SelectSound(0);
                needsRedraw = true;

                if (CountMarked(playerMarked) == 0)
                {
                    StartDealerTurn(); // nothing to swap - no extra review time
                }
                else
                {
                    phase = Phase::PLAYER_REPLACING;
                    phaseStart = millis();
                }
            }
        }
        break;

    case Phase::PLAYER_REPLACING:
        if (Elapsed(REPLACE_DELAY_MS))
        {
            needsRedraw = true;
            phaseStart = millis();

            if (ReplaceNextMarked(playerHand, playerMarked, deck))
            {
                EvaluateHand(playerHand, playerCategory);
                CardSound(0);
            }
            else
            {
                phase = Phase::PLAYER_REVIEW; // player swapped something - give them time to look
            }
        }
        break;

    case Phase::PLAYER_REVIEW:
        if (Elapsed(PLAYER_REVIEW_DELAY_MS))
        {
            StartDealerTurn();
            needsRedraw = true;
        }
        break;

    case Phase::DEALER_INTRO:
        if (Elapsed(DEALER_INTRO_DELAY_MS)) // dealer delay before playing
        {
            phase = Phase::DEALER_TURN;
            phaseStart = millis();
            needsRedraw = true;
        }
        break;

    case Phase::DEALER_TURN:
        if (Elapsed(DEALER_REVEAL_DELAY_MS))
        {
            needsRedraw = true;
            phaseStart = millis();

            if (dealerRevealed < dealerHand.count)
            {
                if (dealerMarked[dealerRevealed]) // swapped card is replaced right before it is revealed
                {
                    dealerMarked[dealerRevealed] = false;
                    ReplaceCardInHand(dealerHand, dealerRevealed, DealCard(deck));
                }

                dealerRevealed++; // reveal next card, one by one
                CardSound(0);
            }
            else
            {
                FinishRound();
            }
        }
        break;

    case Phase::RESULT:
        if (!resultShown)
        {
            if (Elapsed(RESULT_DELAY_MS)) // delay before results
            {
                resultShown = true;
                needsRedraw = true;

                if (outcome == Outcome::PLAYER_WIN)
                {
                    WinSound(0);
                }
                else if (outcome == Outcome::DEALER_WIN)
                {
                    LoseSound(0);
                }
                else
                {
                    TieSound(0);
                }
            }
            break;
        }

        if (input.justPressed[0][1]) // Right / new game
        {
            StopSound();
            SelectSound(0);
            ResetLevel3();
            needsRedraw = true;
        }

        if (input.justPressed[1][0]) // Left / go back to menu
        {
            StopSound();
            SelectSound(0);
            needsRedraw = true;
            return ScreenState::MENU;
        }
        break;
    }

    return ScreenState::POKER;
}

void DrawLevel3(U8G2& u8g2, const InputFrame& input)
{
    (void)input;
    u8g2.clearBuffer();
    u8g2.setDrawColor(1);

    const bool showDealer = phase == Phase::DEALER_TURN || phase == Phase::RESULT;
    const bool cardsVisible = phase != Phase::DEALER_INTRO;

    if (cardsVisible)
    {
        if (showDealer)
        {
            // during the dealer's turn cards not yet revealed are hidden (?)
            bool dealerHidden[POKER_HAND];

            for (int i = 0; i < POKER_HAND; i++)
            {
                dealerHidden[i] = (phase == Phase::DEALER_TURN) && i >= dealerRevealed;
            }

            DrawHand(u8g2, dealerHand.suits, dealerHand.values, dealerHand.count, CARDS_Y, dealerHidden);
        }
        else
        {
            DrawHand(u8g2, playerHand.suits, playerHand.values, playerHand.count, CARDS_Y, playerMarked);
        }
    }

    u8g2.setFont(u8g2_font_5x7_tr);

    const char* owner = "Your cards";
    if (phase == Phase::DEALER_INTRO)
    {
        owner = "Dealer's turn";
    }
    else if (showDealer)
    {
        owner = "Dealer's cards";
    }
    u8g2.drawStr((128 - u8g2.getStrWidth(owner)) / 2, 7, owner);

    // cursor under the selected card
    if (phase == Phase::PLAYER_TURN)
    {
        const int cx = cursor * (CARD_W + CARD_GAP) + CARD_W / 2;
        u8g2.drawTriangle(cx - 3, 48, cx + 3, 48, cx, 45);
    }

    // info line
    char line[28];

    if (phase == Phase::PLAYER_TURN || phase == Phase::PLAYER_REPLACING || phase == Phase::PLAYER_REVIEW)
    {
        u8g2.drawStr(0, 55, CATEGORY_NAMES[(int)playerCategory]);

        if (phase != Phase::PLAYER_REVIEW)
        {
            snprintf(line, sizeof(line), "Swap: %d", CountMarked(playerMarked));
            u8g2.drawStr(128 - u8g2.getStrWidth(line), 55, line);
        }
    }
    else if (phase == Phase::DEALER_TURN)
    {
        snprintf(line, sizeof(line), "Dealer swaps: %d", dealerSwapCount);
        u8g2.drawStr(0, 55, line);
    }
    else if (phase == Phase::RESULT && !resultShown)
    {
        snprintf(line, sizeof(line), "Dealer: %s", CATEGORY_NAMES[(int)dealerCategory]);
        u8g2.drawStr(0, 55, line);
    }

    u8g2.drawHLine(0, 56, SCREEN_WIDTH); // same line as in dino

    // input instructions
    if (phase == Phase::PLAYER_TURN)
    {
        DrawArrow(u8g2, 0, ARROW_Y, ArrowDir::LEFT);
        DrawArrow(u8g2, 9, ARROW_Y, ArrowDir::RIGHT);
        u8g2.drawStr(18, 63, "Move");

        DrawArrow(u8g2, 46, ARROW_Y, ArrowDir::UP);
        u8g2.drawStr(55, 63, "Swap");

        DrawArrow(u8g2, 83, ARROW_Y, ArrowDir::DOWN);
        u8g2.drawStr(92, 63, "OK");
    }
    else if (phase == Phase::RESULT && resultShown)
    {
        DrawArrow(u8g2, 0, ARROW_Y, ArrowDir::LEFT);
        u8g2.drawStr(9, 63, "Menu");

        DrawArrow(u8g2, 50, ARROW_Y, ArrowDir::RIGHT);
        u8g2.drawStr(59, 63, "New");
    }
    else
    {
        u8g2.drawStr(0, 63, "Wait...");
    }

    // result box
    if (phase == Phase::RESULT && resultShown)
    {
        const char* title = "TIE";
        if (outcome == Outcome::PLAYER_WIN)
        {
            title = "YOU WIN!";
        }
        else if (outcome == Outcome::DEALER_WIN)
        {
            title = "YOU LOSE";
        }

        char youLine[28];
        char dealerLine[28];
        snprintf(youLine, sizeof(youLine), "You: %s", CATEGORY_NAMES[(int)playerCategory]);
        snprintf(dealerLine, sizeof(dealerLine), "Dealer: %s", CATEGORY_NAMES[(int)dealerCategory]);

        u8g2.setFont(u8g2_font_helvB10_tr);
        const int titleW = u8g2.getStrWidth(title);

        u8g2.setFont(u8g2_font_5x7_tr);
        const int youW = u8g2.getStrWidth(youLine);
        const int dealerW = u8g2.getStrWidth(dealerLine);

        int innerW = titleW;
        if (youW > innerW) innerW = youW;
        if (dealerW > innerW) innerW = dealerW;

        const int boxW = innerW + 14;
        const int boxH = 38;
        const int boxX = (128 - boxW) / 2;
        const int boxY = 12;

        u8g2.setDrawColor(0);
        u8g2.drawRBox(boxX, boxY, boxW, boxH, 3);
        u8g2.setDrawColor(1);
        u8g2.drawRFrame(boxX, boxY, boxW, boxH, 3);

        u8g2.setFont(u8g2_font_helvB10_tr);
        u8g2.drawStr(boxX + (boxW - titleW) / 2, boxY + 14, title);

        u8g2.setFont(u8g2_font_5x7_tr);
        u8g2.drawStr(boxX + 7, boxY + 25, youLine);
        u8g2.drawStr(boxX + 7, boxY + 34, dealerLine);
    }

    u8g2.sendBuffer();
}
