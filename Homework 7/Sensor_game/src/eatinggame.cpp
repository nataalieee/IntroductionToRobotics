#include "eatinggame.h"
#include "buzzer.h"
#include "display.h"
#include "gamelogic.h"
#include "sprites.h"
#include "esp_random.h"
#include <cstdio>
#include <cstring>

// Control inclinatie IMU
#define IMU_AXIS accelY
static constexpr float IMU_INVERT = -1.0f;
static constexpr float TILT_DEADZONE = 0.20f;
static constexpr float TILT_FAST = 0.50f;
static constexpr int MOVE_SLOW_MS = 170;
static constexpr int MOVE_FAST_MS = 85;

// Reguli si geometrie teren
static constexpr uint32_t PLAY_COLS = 11; // 0..10 teren, 11..15 HUD
static constexpr uint32_t HUD_COL = 11;
static constexpr uint8_t TARGET_GOOD = 10;
static constexpr uint8_t MAX_BOMBS = 3;

// Probabilitati spawn: 40% peste, 40% bobita, 20% bomba
static constexpr uint32_t SPAWN_ROLL_MAX = 10;
static constexpr uint32_t FISH_ROLL_LIMIT = 4;
static constexpr uint32_t KIBBLE_ROLL_LIMIT = 8;

// Fizica si animatie
static constexpr int SPAWN_Y_PRIMARY = -7;
static constexpr int SPAWN_Y_SECONDARY = -15;
static constexpr int DESPAWN_Y = 15;
static constexpr int CATCH_Y_MIN = 3;
static constexpr int CATCH_Y_MAX = 12;
static constexpr uint32_t STEP_MIN_MS = 75;
static constexpr uint32_t STEP_SPAN_MS = 45;
static constexpr int64_t EAT_ANIM_MS = 200;

enum ItemType : uint8_t
{
    ITEM_TYPE_FISH = 0,
    ITEM_TYPE_KIBBLE = 1,
    ITEM_TYPE_BOMB = 2
};

enum MiniSlot : uint8_t
{
    SLOT_CAT_IDLE = 0,
    SLOT_CAT_EAT = 1,
    SLOT_HUD_BOMB = 2,
    SLOT_OBJ0_TOP = 3,
    SLOT_OBJ0_BOT = 4,
    SLOT_OBJ1_TOP = 5,
    SLOT_OBJ1_BOT = 6
};

struct FallingItem
{
    uint32_t col;
    uint8_t type;
    int y; // pozitie verticala in pixeli (-7..15)
    int64_t lastStep;
    uint32_t stepMs;
};

static const uint8_t *const ITEM_SPRITES[3] = {ITEM_FISH, ITEM_KIBBLE, ITEM_BOMB};

static uint32_t catCol = PLAY_COLS / 2;
static uint8_t goodCaught = 0;
static uint8_t bombsCaught = 0;
static int64_t lastMoveMs = 0;
static int64_t eatAnimUntil = 0;
static EatingGameStatus status = EATING_RUNNING;
static FallingItem items[2];
static uint8_t prevScreen[2][16];

static uint8_t pickItemType()
{
    uint32_t nrChosen = esp_random() % SPAWN_ROLL_MAX;
    if (nrChosen < FISH_ROLL_LIMIT)
        return ITEM_TYPE_FISH;
    if (nrChosen < KIBBLE_ROLL_LIMIT)
        return ITEM_TYPE_KIBBLE;
    return ITEM_TYPE_BOMB;
}

static void spawnItem(int idx, int startY)
{
    int other = 1 - idx;
    uint32_t col;
    do
    {
        col = esp_random() % PLAY_COLS;
    } while (col == items[other].col);

    items[idx].col = col;
    items[idx].type = pickItemType();
    items[idx].y = startY;
    items[idx].lastStep = millis();
    items[idx].stepMs = STEP_MIN_MS + (esp_random() % STEP_SPAN_MS);
}

static void checkCatch(int idx)
{
    if (items[idx].col != catCol || items[idx].y < CATCH_Y_MIN || items[idx].y > CATCH_Y_MAX)
        return;

    if (items[idx].type == ITEM_TYPE_BOMB)
    {
        bombsCaught++;
        if (bombsCaught >= MAX_BOMBS)
        {
            status = EATING_LOST;
            return;
        }
        buzzerPlay(BUZZER_BOMB_HIT);
    }
    else
    {
        goodCaught++;
        eatAnimUntil = millis() + EAT_ANIM_MS;
        buzzerPlay(BUZZER_EAT_BITE);
        if (goodCaught >= TARGET_GOOD)
        {
            status = EATING_WON;
            return;
        }
    }

    spawnItem(idx, SPAWN_Y_PRIMARY);
}

static void renderSlidingItem(int idx, uint8_t slotTop, uint8_t slotBot, uint8_t curr[2][16])
{
    int y = items[idx].y;
    if (y < SPAWN_Y_PRIMARY || y > DESPAWN_Y)
        return;

    uint8_t topChar[8] = {0};
    uint8_t botChar[8] = {0};
    const uint8_t *sprite = ITEM_SPRITES[items[idx].type];

    // Imparte sprite-ul de 8px intre randul de sus si cel de jos
    for (int p = 0; p < 16; p++)
    {
        int srcRow = p - y;
        uint8_t bits = (srcRow >= 0 && srcRow < 8) ? sprite[srcRow] : 0b00000;
        if (p < 8)
            topChar[p] = bits;
        else
            botChar[p - 8] = bits;
    }

    lcdCreateChar(slotTop, topChar);
    lcdCreateChar(slotBot, botChar);

    uint32_t col = items[idx].col;
    if (y < 8)
        curr[0][col] = slotTop;
    if (y > 0)
        curr[1][col] = slotBot;
}

EatingGameStatus eatingGameUpdate(const ImuData &imu)
{
    if (status != EATING_RUNNING)
        return status;

    int64_t now = millis();
    float tilt = imu.IMU_AXIS * IMU_INVERT;
    float absTilt = (tilt >= 0.0f) ? tilt : -tilt;

    if (absTilt > TILT_DEADZONE)
    {
        int moveInterval = (absTilt > TILT_FAST) ? MOVE_FAST_MS : MOVE_SLOW_MS;
        if (now - lastMoveMs >= moveInterval)
        {
            lastMoveMs = now;
            if (tilt < 0.0f && catCol > 0)
                catCol--;
            else if (tilt > 0.0f && catCol < PLAY_COLS - 1)
                catCol++;

            for (int i = 0; i < 2; i++)
            {
                checkCatch(i);
                if (status != EATING_RUNNING)
                    return status;
            }
        }
    }

    for (int i = 0; i < 2; i++)
    {
        if (now - items[i].lastStep < items[i].stepMs)
            continue;

        items[i].lastStep = now;
        items[i].y++;

        checkCatch(i);
        if (status != EATING_RUNNING)
            return status;

        if (items[i].y > DESPAWN_Y)
            spawnItem(i, SPAWN_Y_PRIMARY);
    }

    return status;
}

void eatingGameRender()
{
    uint8_t curr[2][16];
    memset(curr, ' ', sizeof(curr));

    renderSlidingItem(0, SLOT_OBJ0_TOP, SLOT_OBJ0_BOT, curr);
    renderSlidingItem(1, SLOT_OBJ1_TOP, SLOT_OBJ1_BOT, curr);

    curr[1][catCol] = (millis() < eatAnimUntil) ? SLOT_CAT_EAT : SLOT_CAT_IDLE;

    char topHud[12];
    snprintf(topHud, sizeof(topHud), "%2u/%u", goodCaught, TARGET_GOOD);
    memcpy(&curr[0][HUD_COL], topHud, 5);

    curr[1][HUD_COL + 1] = SLOT_HUD_BOMB;
    char botHud[12];
    snprintf(botHud, sizeof(botHud), "%u/%u", bombsCaught, MAX_BOMBS);
    memcpy(&curr[1][HUD_COL + 2], botHud, 3);

    for (uint8_t r = 0; r < 2; r++)
    {
        for (uint8_t c = 0; c < 16; c++)
        {
            if (curr[r][c] == prevScreen[r][c])
                continue;

            lcdSetCursor(c, r);
            lcdData(curr[r][c]);
            prevScreen[r][c] = curr[r][c];
        }
    }
}

void eatingGameReset()
{
    catCol = PLAY_COLS / 2;
    goodCaught = 0;
    bombsCaught = 0;
    lastMoveMs = millis();
    eatAnimUntil = 0;
    status = EATING_RUNNING;
    memset(prevScreen, 0xFF, sizeof(prevScreen));

    items[0].col = PLAY_COLS;
    items[1].col = PLAY_COLS;
    spawnItem(0, SPAWN_Y_PRIMARY);
    spawnItem(1, SPAWN_Y_SECONDARY);
}

void eatingGameInitDisplay()
{
    lcdCreateChar(SLOT_CAT_IDLE, MINI_CAT_IDLE);
    lcdCreateChar(SLOT_CAT_EAT, MINI_CAT_EAT);
    lcdCreateChar(SLOT_HUD_BOMB, ITEM_BOMB);
    memset(prevScreen, 0xFF, sizeof(prevScreen));
}

void eatingGameShiftTimers(int64_t deltaMs)
{
    lastMoveMs += deltaMs;
    if (eatAnimUntil > 0)
        eatAnimUntil += deltaMs;

    items[0].lastStep += deltaMs;
    items[1].lastStep += deltaMs;
}