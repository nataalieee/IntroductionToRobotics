#include "sprites.h"
#include "display.h"
#include "gamelogic.h"

static constexpr int64_t TIMER_TOTAL_PIXELS = 80;
static constexpr int64_t TIMER_CELL_PIXELS = 5;
static constexpr uint8_t TIMER_FULL_SLOT = 4;
static constexpr uint8_t TIMER_SLOTS_COUNT = 5;

static void loadSlots(const uint8_t *const patterns[], uint8_t count)
{
    for (uint8_t i = 0; i < count; i++)
    {
        lcdCreateChar(i, patterns[i]);
    }
}

void loadIdleSprites()
{
    const uint8_t *const patterns[] = {
        CAT_TOP_L,
        CAT_TOP_R,
        CAT_NEUTRAL_BOT_L,
        CAT_NEUTRAL_BOT_R,
        HAPPY_FACE,
        FOOD_ICON,
        ICON_HEART
    };
    loadSlots(patterns, 7);
    lcdSetCursor(0, 0);
}

void setCatBlink(bool closed)
{
    lcdCreateChar(2, closed ? CAT_BLINK_BOT_L : CAT_NEUTRAL_BOT_L);
    lcdCreateChar(3, closed ? CAT_BLINK_BOT_R : CAT_NEUTRAL_BOT_R);
    lcdSetCursor(0, 0);
}

void loadHungrySprites()
{
    const uint8_t *const patterns[] = {
        MINI_CAT_IDLE,
        MINI_CAT_EAT,
        ITEM_FISH,
        ITEM_KIBBLE,
        ITEM_BOMB
    };
    loadSlots(patterns, 5);
    lcdSetCursor(0, 0);
}

void loadTimerSprites()
{
    for (uint8_t i = 0; i < TIMER_SLOTS_COUNT; i++)
    {
        lcdCreateChar(i, timerSprites[i]);
    }
}

void loadOutcomeSprites(OutcomeMood mood)
{
    if (mood == LOVING)
    {
        const uint8_t *const patterns[] = {
            CAT_TOP_L, CAT_TOP_R, CAT_LOVE_BOT_L, CAT_LOVE_BOT_R, HEART_SMALL, ICON_HEART
        };
        loadSlots(patterns, 6);
    }
    else if (mood == HAPPY)
    {
        const uint8_t *const patterns[] = {
            CAT_TOP_L, CAT_TOP_R, CAT_HAPPY_BOT_L, CAT_HAPPY_BOT_R, SPARKLE_1, SPARKLE_2
        };
        loadSlots(patterns, 6);
    }
    else if (mood == SLEEPING)
    {
        const uint8_t *const patterns[] = {
            CAT_SLEEP_TOP_L, CAT_SLEEP_TOP_R, CAT_SLEEP_BOT_L, CAT_SLEEP_BOT_R,
            ICON_SLEEP_Z_SMALL, ICON_SLEEP_Z_BIG
        };
        loadSlots(patterns, 6);
    }
    else
    {
        const uint8_t *const patterns[] = {
            CAT_SAD_TOP_L, CAT_SAD_TOP_R, CAT_SAD_BOT_L, CAT_SAD_BOT_R
        };
        loadSlots(patterns, 4);
    }

    lcdSetCursor(0, 0);
}

void loadGameOverSprites()
{
    const uint8_t *const patterns[] = {
        CAT_DEAD_F0_TOP_L,
        CAT_DEAD_F0_TOP_R,
        CAT_DEAD_BOT_L,
        CAT_DEAD_BOT_R,
        CAT_DEAD_F1_TOP_L,
        CAT_DEAD_F1_TOP_R
    };
    loadSlots(patterns, 6);

    if (currentLosingState == NO_FED)
        lcdCreateChar(6, ICON_NO_FED);
    else if (currentLosingState == NO_LOVE)
        lcdCreateChar(6, ICON_NO_LOVE);
    else if (currentLosingState == NO_HEALTH)
        lcdCreateChar(6, ICON_NO_HEALTH);
}

void drawCat2x2(uint8_t startCol)
{
    lcdSetCursor(startCol, 0);
    lcdData(0);
    lcdData(1);
    lcdSetCursor(startCol, 1);
    lcdData(2);
    lcdData(3);
}

void drawHeart()
{
    lcdData(6);
}

void drawHappyIcon()
{
    lcdData(4);
}

void drawFoodIcon()
{
    lcdData(5);
}

void deletePixel(uint8_t col, uint8_t row)
{
    if (row >= 2 || col >= 16)
        return;

    lcdSetCursor(col, row);
    lcdData(' ');
}

void drawTimerBar(int64_t t, int64_t totalTime)
{
    if (totalTime <= 0)
        return;

    if (t < 0)
        t = 0;
    if (t > totalTime)
        t = totalTime;

    int64_t totalPixels = (t * TIMER_TOTAL_PIXELS) / totalTime;

    lcdSetCursor(0, 1);
    for (int64_t col = 0; col < 16; col++)
    {
        int64_t cellPixels = totalPixels - (col * TIMER_CELL_PIXELS);
        if (cellPixels <= 0)
            lcdData(' ');
        else if (cellPixels >= TIMER_CELL_PIXELS)
            lcdData(TIMER_FULL_SLOT);
        else
            lcdData(cellPixels - 1);
    }
}