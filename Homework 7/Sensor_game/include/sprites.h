#pragma once
#include <cstdint>

enum OutcomeMood
{
    LOVING,
    HAPPY,
    SAD,
    SLEEPING
};

// ============================================================================
// PACHET 1: IDLE & RESULTS
// ============================================================================
constexpr uint8_t CAT_TOP_L[8] = {
    0b00000,
    0b00000,
    0b01000,
    0b11000,
    0b11100,
    0b10110,
    0b10011,
    0b10000
};
constexpr uint8_t CAT_TOP_R[8] = {
    0b00000,
    0b00000,
    0b00010,
    0b00011,
    0b00111,
    0b01101,
    0b11001,
    0b00001
};
constexpr uint8_t CAT_NEUTRAL_BOT_L[8] = {
    0b10110,
    0b10110,
    0b10001,
    0b11010,
    0b10001,
    0b01000,
    0b00111,
    0b00000
};
constexpr uint8_t CAT_NEUTRAL_BOT_R[8] = {
    0b01101,
    0b01101,
    0b10001,
    0b01011,
    0b10001,
    0b00010,
    0b11100,
    0b00000
};
constexpr uint8_t CAT_BLINK_BOT_L[8] = {
    0b10000,
    0b10110,
    0b10001,
    0b11010,
    0b10001,
    0b01000,
    0b00111,
    0b00000
};
constexpr uint8_t CAT_BLINK_BOT_R[8] = {
    0b00001,
    0b01101,
    0b10001,
    0b01011,
    0b10001,
    0b00010,
    0b11100,
    0b00000
};
constexpr uint8_t HAPPY_FACE[8] = {
    0b00000,
    0b01010,
    0b01010,
    0b00000,
    0b10001,
    0b01110,
    0b00000,
    0b00000
};
constexpr uint8_t FOOD_ICON[8] = {
    0b00110,
    0b01111,
    0b01111,
    0b00111,
    0b00100,
    0b01000,
    0b11000,
    0b00000
};
constexpr uint8_t ICON_HEART[8] = {
    0b00000,
    0b01010,
    0b11111,
    0b11111,
    0b01110,
    0b00100,
    0b00000,
    0b00000
};

// ============================================================================
// PACHET 2: MINI-GAME "I'M HUNGRY"
// ============================================================================
constexpr uint8_t MINI_CAT_IDLE[8] = {
    0b10001,
    0b11011,
    0b11111,
    0b10101,
    0b11111,
    0b11011,
    0b01110,
    0b00000
};
constexpr uint8_t MINI_CAT_EAT[8] = {
    0b10001,
    0b11011,
    0b11111,
    0b10101,
    0b11011,
    0b10001,
    0b01110,
    0b00000
};
constexpr uint8_t ITEM_FISH[8] = {
    0b00000,
    0b00110,
    0b10111,
    0b11101,
    0b10111,
    0b00110,
    0b00000,
    0b00000
};
constexpr uint8_t ITEM_KIBBLE[8] = {
    0b00000,
    0b00000,
    0b01110,
    0b11011,
    0b11111,
    0b01110,
    0b00000,
    0b00000
};
constexpr uint8_t ITEM_BOMB[8] = {
    0b00101,
    0b00010,
    0b01110,
    0b11111,
    0b11011,
    0b11111,
    0b01110,
    0b00000
};

// ============================================================================
// PACHET 3: OUTCOME
// ============================================================================
constexpr uint8_t CAT_LOVE_BOT_L[8] = {
    0b10100,
    0b11010,
    0b10001,
    0b11010,
    0b10001,
    0b01000,
    0b00111,
    0b00000
};
constexpr uint8_t CAT_LOVE_BOT_R[8] = {
    0b00101,
    0b01011,
    0b10001,
    0b01011,
    0b10001,
    0b00010,
    0b11100,
    0b00000
};
constexpr uint8_t HEART_SMALL[8] = {
    0b00000,
    0b00000,
    0b01010,
    0b11111,
    0b01110,
    0b00100,
    0b00000,
    0b00000
};
constexpr uint8_t CAT_HAPPY_BOT_L[8] = {
    0b10110,
    0b10110,
    0b10001,
    0b11011,
    0b10011,
    0b01001,
    0b00111,
    0b00000
};
constexpr uint8_t CAT_HAPPY_BOT_R[8] = {
    0b01101,
    0b01101,
    0b10001,
    0b11011,
    0b11001,
    0b10010,
    0b11100,
    0b00000
};
constexpr uint8_t SPARKLE_1[8] = {
    0b00100,
    0b00100,
    0b11111,
    0b00100,
    0b00100,
    0b00000,
    0b00000,
    0b00000
};
constexpr uint8_t SPARKLE_2[8] = {
    0b10001,
    0b01010,
    0b00100,
    0b01010,
    0b10001,
    0b00000,
    0b00000,
    0b00000
};
constexpr uint8_t CAT_SAD_TOP_L[8] = {
    0b00000,
    0b01110,
    0b11111,
    0b11000,
    0b10000,
    0b10010,
    0b10110,
    0b10110
};
constexpr uint8_t CAT_SAD_TOP_R[8] = {
    0b00000,
    0b01110,
    0b11111,
    0b00011,
    0b00001,
    0b01001,
    0b01101,
    0b01101
};
constexpr uint8_t CAT_SAD_BOT_L[8] = {
    0b10000,
    0b10001,
    0b10000,
    0b10001,
    0b11010,
    0b01000,
    0b00111,
    0b00000
};
constexpr uint8_t CAT_SAD_BOT_R[8] = {
    0b00001,
    0b10001,
    0b00001,
    0b10001,
    0b01011,
    0b00010,
    0b11100,
    0b00000
};

// ============================================================================
// PACHET 4: GAME OVER
// ============================================================================
constexpr uint8_t CAT_DEAD_F0_TOP_L[8] = {
    0b00111,
    0b00000,
    0b01000,
    0b11000,
    0b11100,
    0b10110,
    0b10011,
    0b10000
};
constexpr uint8_t CAT_DEAD_F0_TOP_R[8] = {
    0b11100,
    0b00000,
    0b00010,
    0b00011,
    0b00111,
    0b01101,
    0b11001,
    0b00001
};
constexpr uint8_t CAT_DEAD_F1_TOP_L[8] = {
    0b00000,
    0b00111,
    0b01000,
    0b11000,
    0b11100,
    0b10110,
    0b10011,
    0b10000
};
constexpr uint8_t CAT_DEAD_F1_TOP_R[8] = {
    0b00000,
    0b11100,
    0b00010,
    0b00011,
    0b00111,
    0b01101,
    0b11001,
    0b00001
};
constexpr uint8_t CAT_DEAD_BOT_L[8] = {
    0b11010,
    0b10100,
    0b11010,
    0b10001,
    0b10011,
    0b01000,
    0b00111,
    0b00000
};
constexpr uint8_t CAT_DEAD_BOT_R[8] = {
    0b01011,
    0b00101,
    0b01011,
    0b10001,
    0b11001,
    0b00010,
    0b11100,
    0b00000
};
constexpr uint8_t ICON_NO_FED[8] = {
    0b00000,
    0b01001,
    0b11011,
    0b11110,
    0b11011,
    0b01001,
    0b00000,
    0b00000
};
constexpr uint8_t ICON_NO_LOVE[8] = {
    0b00000,
    0b01010,
    0b11101,
    0b11011,
    0b10111,
    0b01110,
    0b00100,
    0b00000
};
constexpr uint8_t ICON_NO_HEALTH[8] = {
    0b00000,
    0b01110,
    0b10101,
    0b11111,
    0b01110,
    0b01010,
    0b00000,
    0b00000
};

// ============================================================================
// PACHET 5: SLEEP & TIMER & FED
// ============================================================================
constexpr uint8_t CAT_SLEEP_TOP_L[8] = {
    0b00000,
    0b01110,
    0b11111,
    0b11000,
    0b10000,
    0b10000,
    0b10101,
    0b10010
};
constexpr uint8_t CAT_SLEEP_TOP_R[8] = {
    0b00000,
    0b01110,
    0b11111,
    0b00011,
    0b00001,
    0b00001,
    0b10101,
    0b01001
};
constexpr uint8_t CAT_SLEEP_BOT_L[8] = {
    0b10000,
    0b10001,
    0b10000,
    0b10010,
    0b11001,
    0b01000,
    0b00111,
    0b00000
};
constexpr uint8_t CAT_SLEEP_BOT_R[8] = {
    0b00001,
    0b10001,
    0b00001,
    0b01001,
    0b10011,
    0b00010,
    0b11100,
    0b00000
};
constexpr uint8_t ICON_SLEEP_Z_SMALL[8] = {
    0b00000,
    0b00000,
    0b00000,
    0b01110,
    0b00010,
    0b00100,
    0b01110,
    0b00000
};
constexpr uint8_t ICON_SLEEP_Z_BIG[8] = {
    0b00000,
    0b11111,
    0b00001,
    0b00010,
    0b00100,
    0b01000,
    0b11111,
    0b00000
};
constexpr uint8_t timerSprites[5][8] = {
    {0b00000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b00000},
    {0b00000, 0b11000, 0b11000, 0b11000, 0b11000, 0b11000, 0b11000, 0b00000},
    {0b00000, 0b11100, 0b11100, 0b11100, 0b11100, 0b11100, 0b11100, 0b00000},
    {0b00000, 0b11110, 0b11110, 0b11110, 0b11110, 0b11110, 0b11110, 0b00000},
    {0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b00000}
};
constexpr uint8_t CAT_FED_1[8] = {
    0b10001,
    0b11011,
    0b11111,
    0b10101,
    0b11111,
    0b11011,
    0b01110,
    0b00000
};
constexpr uint8_t CAT_FED_2[8] = {
    0b10001,
    0b11011,
    0b11111,
    0b10101,
    0b11111,
    0b10101,
    0b01110,
    0b00000
};

void loadIdleSprites();
void setCatBlink(bool closed);
void loadHungrySprites();
void loadTimerSprites();
void loadOutcomeSprites(OutcomeMood mood);
void loadGameOverSprites();

void drawCat2x2(uint8_t startCol);
void drawHeart();
void drawHappyIcon();
void drawFoodIcon();
void deletePixel(uint8_t col, uint8_t row);
void drawTimerBar(int64_t t, int64_t totalTime);