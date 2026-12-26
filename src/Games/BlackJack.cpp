#include "BlackJack.h"
#include "Cards.h"
#include "Screen.h"
#include "Sounds.h"

namespace
{
    enum class Phase { DEALING, PLAYER_TURN, PLAYER_DRAWING, DEALER_INTRO, DEALER_TURN, RESULT }; // game phases
    enum class Outcome { PLAYER_WIN, DEALER_WIN, PUSH };

    constexpr unsigned long DEAL_DELAY_MS = 800;
    constexpr unsigned long DRAW_DELAY_MS = 1200;
    constexpr unsigned long DEALER_INTRO_DELAY_MS = 800;
    constexpr unsigned long RESULT_DELAY_MS = 1500;

    constexpr int CARDS_Y = 9; // same card height as in poker

    Phase phase = Phase::DEALING;
    Outcome outcome = Outcome::PUSH;
    unsigned long phaseStart = 0;
    int dealStep = 0;
    bool resultShown = false;
    bool playerBlackjack = false;

    int playerCardsSum = 0;
    Hand playerHand;

    int croupierCardsSum = 0;
    Hand croupierHand;
    int dealerShown = 0;

    Deck deck;

    bool Elapsed(unsigned long ms)
    {
        return millis() - phaseStart >= ms;
    }

    void StartDealerTurn()
    {
        phase = Phase::DEALER_INTRO;
        phaseStart = millis();
    }

    void FinishRound()
    {
        dealerShown = croupierHand.count;

        if (playerBlackjack) // player has 21, automatic win
        {
            outcome = Outcome::PLAYER_WIN;
        }
        else if (playerCardsSum > 21)
        {
            outcome = Outcome::DEALER_WIN;
        }
        else if (croupierCardsSum > 21 || playerCardsSum > croupierCardsSum)
        {
            outcome = Outcome::PLAYER_WIN;
        }
        else if (playerCardsSum < croupierCardsSum)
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

void ResetBlackjack()
{
    randomSeed(micros() ^ esp_random());

    ResetDeck(deck);
    ClearHand(playerHand);
    ClearHand(croupierHand);

    playerCardsSum = 0;
    croupierCardsSum = 0;
    dealerShown = 0;
    resultShown = false;
    playerBlackjack = false;

    dealStep = 0;
    phase = Phase::DEALING;
    phaseStart = millis();
}

ScreenState UpdateBlackjack(const InputFrame& input, bool& needsRedraw)
{
    switch (phase)
    {

    case Phase::DEALING:
        if (Elapsed(DEAL_DELAY_MS))
        {
            if (dealStep % 2 == 0)
            {
                AddCardToHand(playerHand, DealCard(deck));
                playerCardsSum = HandValue(playerHand.values, playerHand.count);
            }
            else
            {
                AddCardToHand(croupierHand, DealCard(deck));
                croupierCardsSum = HandValue(croupierHand.values, croupierHand.count);
            }
            CardSound(0);

            dealStep++;
            phaseStart = millis();
            needsRedraw = true;

            if (dealStep >= 4) // player and dealer have 2 cards each
            {
                if (playerCardsSum == 21) // player won with starting cards
                {
                    playerBlackjack = true;
                    FinishRound(); // skipping dealer turn
                }
                else
                {
                    phase = Phase::PLAYER_TURN;
                }
            }
        }
        break;

    case Phase::PLAYER_TURN:

        // End drawing cards
        if (input.justPressed[1][1]) // Down
        {
            SelectSound(0);
            StartDealerTurn();
            needsRedraw = true;
        }

        // Draw new card
        if (input.justPressed[0][1]) // Right
        {
            needsRedraw = true;

            if (playerHand.count < MAX_HAND)
            {
                SelectSound(0);
                phase = Phase::PLAYER_DRAWING;
                phaseStart = millis();
            }
        }
        break;

    case Phase::PLAYER_DRAWING:
        if (Elapsed(DRAW_DELAY_MS))
        {
            AddCardToHand(playerHand, DealCard(deck));
            playerCardsSum = HandValue(playerHand.values, playerHand.count);
            CardSound(0);
            needsRedraw = true;

            if (playerCardsSum > 21)
            {
                FinishRound(); // player lost, too many cards
            }
            else if (playerCardsSum == 21)
            {
                playerBlackjack = true;
                FinishRound(); // player won, dealer does not play
            }
            else if (playerHand.count >= MAX_HAND)
            {
                StartDealerTurn(); // player cant get more cards
            }
            else
            {
                phase = Phase::PLAYER_TURN; // getting back to selecting next move
            }
        }
        break;

    case Phase::DEALER_INTRO:
        if (Elapsed(DEALER_INTRO_DELAY_MS)) // dealer delay before playing
        {
            dealerShown = 0;
            phase = Phase::DEALER_TURN;
            phaseStart = millis();
            needsRedraw = true;
        }
        break;

    case Phase::DEALER_TURN:
        if (Elapsed(DRAW_DELAY_MS))
        {
            needsRedraw = true;
            phaseStart = millis();

            // if dealer has less than 17 he needs to draw cards
            if (dealerShown < croupierHand.count)
            {
                dealerShown++;
                CardSound(0);
            }
            else if (croupierCardsSum < 17 && croupierHand.count < MAX_HAND && deck.remaining > 0)
            {
                AddCardToHand(croupierHand, DealCard(deck));
                croupierCardsSum = HandValue(croupierHand.values, croupierHand.count);
                dealerShown++;
                CardSound(0);
            }
            else
            {
                FinishRound();
            }
        }
        break;

    case Phase::RESULT: // resulting who won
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
            ResetBlackjack();
            needsRedraw = true;
        }

        if (input.justPressed[1][0]) // left / go back to menu
        {
            StopSound();
            SelectSound(0);
            needsRedraw = true;
            return ScreenState::MENU;
        }
        break;
    }

    return ScreenState::BLACKJACK;
}

void DrawBlackjack(U8G2& u8g2, const InputFrame& input)
{
    (void)input;
    u8g2.clearBuffer();
    u8g2.setDrawColor(1);

    const bool showCroupier = phase == Phase::DEALER_INTRO || phase == Phase::DEALER_TURN || (phase == Phase::RESULT && playerCardsSum <= 21 && !playerBlackjack); // checking if player can see dealer cards
    const bool cardsVisible = phase != Phase::DEALER_INTRO; // if card can be visible

    if (cardsVisible)
    {
        if (showCroupier)
        {
            DrawHand(u8g2, croupierHand.suits, croupierHand.values, dealerShown, CARDS_Y); // drawing dealer s cards
        }
        else
        {
            DrawHand(u8g2, playerHand.suits, playerHand.values, playerHand.count, CARDS_Y); // drawing player s cards
        }
    }

    u8g2.setFont(u8g2_font_5x7_tr);

    const char* owner = showCroupier ? "Dealer's cards" : "Your cards";
    u8g2.drawStr((128 - u8g2.getStrWidth(owner)) / 2, 8, owner);

    char line[24]; // represents total cards of player and dealer
    snprintf(line, sizeof(line), "Total: %d", playerCardsSum); // Drawing sum of player Cards
    u8g2.drawStr(0, 55, line);

    if (showCroupier && cardsVisible)
    {
        if (dealerShown > 0)
        {
            snprintf(line, sizeof(line), "Dealer: %d", HandValue(croupierHand.values, dealerShown)); // drawing first card that dealer got
        }
        else
        {
            snprintf(line, sizeof(line), "Dealer: ?");
        }
    }
    else
    {
        snprintf(line, sizeof(line), "Dealer: %s", croupierHand.count > 0 ? croupierHand.values[0] : "?");
    }

    u8g2.drawStr(70, 55, line);

    u8g2.drawHLine(0, 56, SCREEN_WIDTH); // same line as in dino

    if (phase == Phase::PLAYER_TURN) // playtime instructions Right Draw Down Stop
    {
        DrawArrow(u8g2, 0, 57, ArrowDir::DOWN);
        u8g2.drawStr(9, 63, "Stop");

        DrawArrow(u8g2, 48, 57, ArrowDir::RIGHT);
        u8g2.drawStr(57, 63, "Draw");
    }
    else if (phase == Phase::RESULT && resultShown) // After gameInstrustions
    {
        DrawArrow(u8g2, 0, 57, ArrowDir::LEFT);
        u8g2.drawStr(9, 63, "Menu");

        DrawArrow(u8g2, 50, 57, ArrowDir::RIGHT);
        u8g2.drawStr(59, 63, "New");
    }
    else // player cant press anything, when 1) drawing cards, 2) dealer turn 3) waiting for game to end
    {
        u8g2.drawStr(0, 63, "Wait...");
    }

    if (phase == Phase::RESULT && resultShown)
    {
        const char* text = "TIE";
        if (outcome == Outcome::PLAYER_WIN)
        {
            text = "YOU WIN!";
        }
        else if (outcome == Outcome::DEALER_WIN) // if player have more than 21 cards bust massage else normal lose
        {
            text = playerCardsSum > 21 ? "BUST!" : "YOU LOSE";
        }

        u8g2.setFont(u8g2_font_helvB10_tr);
        const int textW = u8g2.getStrWidth(text);
        const int boxW = textW + 14;
        const int boxH = 22;
        const int boxX = (128 - boxW) / 2;
        const int boxY = 20;

        u8g2.setDrawColor(0);
        u8g2.drawRBox(boxX, boxY, boxW, boxH, 3);
        u8g2.setDrawColor(1);
        u8g2.drawRFrame(boxX, boxY, boxW, boxH, 3);
        u8g2.drawStr(boxX + 7, boxY + 16, text);
    }

    u8g2.sendBuffer();
}
