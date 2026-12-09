#include "display.h"
#include "eatinggame.h"
#include "gamelogic.h"
#include "hardware.h"
#include "sprites.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include <cstdio>

// Geometrie si timpi LCD
static constexpr uint8_t LCD_COLS = 16;
static constexpr uint8_t LCD_ROWS = 2;
static constexpr uint8_t LCD_ROW0_ADDR = 0x80;
static constexpr uint8_t LCD_ROW1_ADDR = 0xC0;
static constexpr uint8_t LCD_CGRAM_ADDR = 0x40;
static constexpr uint8_t LCD_CMD_CLEAR = 0x01;
static constexpr uint8_t LCD_CMD_HOME = 0x02;

static constexpr uint32_t LCD_NIBBLE_SETUP_US = 1;
static constexpr uint32_t LCD_ENABLE_PULSE_US = 2;
static constexpr uint32_t LCD_BYTE_DELAY_US = 100;
static constexpr uint32_t LCD_CLEAR_HOME_US = 3000;

// Intervale animatii (ms)
static constexpr int64_t DISPLAY_REFRESH_MS = 70;
static constexpr int64_t BLINK_CLOSED_MS = 150;
static constexpr int64_t BLINK_OPEN_MS = 2500;
static constexpr int64_t IDLE_WALK_MS = 750;
static constexpr uint8_t IDLE_MAX_COL = 3;
static constexpr int64_t OUTCOME_ICON_MS = 350;
static constexpr int64_t DEAD_HALO_MS = 450;
static constexpr int64_t SLEEP_ZZZ_MS = 450;
static constexpr int64_t FED_ANIM_MS = 300;

// Stare globala display
volatile DisplayState currentDisplayState = IDLED;
volatile DisplayState prevDisplayState = NONE;

// Stare interna animatii
static int64_t prevDisplayTime = 0;
static bool catBlink = false;
static int64_t prevBlinkTime = 0;
static uint8_t catColIdle = 0;
static bool movingRight = true;
static int64_t prevMoveTime = 0;

void lcdWriteNibble(uint8_t value)
{
    for (int i = 0; i < 4; i++)
    {
        gpio_set_level(LCD_DATA[i], (value >> i) & 1);
    }
    esp_rom_delay_us(LCD_NIBBLE_SETUP_US);
    gpio_set_level(LCD_E, 1);
    esp_rom_delay_us(LCD_ENABLE_PULSE_US);
    gpio_set_level(LCD_E, 0);
    esp_rom_delay_us(LCD_NIBBLE_SETUP_US);
}

void lcdWriteByte(uint8_t value, bool data)
{
    gpio_set_level(LCD_RS, data ? 1 : 0);
    lcdWriteNibble(value >> 4);
    lcdWriteNibble(value & 0x0F);
    esp_rom_delay_us(LCD_BYTE_DELAY_US);
}

void lcdCommand(uint8_t command)
{
    lcdWriteByte(command, false);
    if (command == LCD_CMD_CLEAR || command == LCD_CMD_HOME)
        esp_rom_delay_us(LCD_CLEAR_HOME_US);
}

void lcdClear()
{
    lcdCommand(LCD_CMD_CLEAR);
}

void lcdData(uint8_t value)
{
    lcdWriteByte(value, true);
}

void lcdSetCursor(uint8_t column, uint8_t row)
{
    if (column >= LCD_COLS || row >= LCD_ROWS)
        return;
    lcdCommand((row == 0 ? LCD_ROW0_ADDR : LCD_ROW1_ADDR) + column);
}

void lcdPrint(const char *text)
{
    while (*text)
    {
        lcdData(*text++);
    }
}

void lcdCreateChar(uint8_t slot, const uint8_t pattern[8])
{
    if (slot >= 8)
        return;
    lcdCommand(LCD_CGRAM_ADDR | (slot << 3));
    for (int i = 0; i < 8; i++)
    {
        lcdData(pattern[i] & 0x1F);
    }
}

static void drawCornerAnim(bool reset, uint8_t topLeftSlot, uint8_t botRightSlot, uint8_t botLeftSlot, uint8_t topRightSlot)
{
    static int64_t prevAnimTime = 0;
    static bool toggle = false;
    int64_t now = millis();

    if (reset)
    {
        drawCat2x2(1);
        toggle = false;
        prevAnimTime = 0;
    }

    if (now - prevAnimTime < OUTCOME_ICON_MS)
        return;

    if (!toggle)
    {
        deletePixel(0, 1);
        deletePixel(3, 0);
        lcdSetCursor(0, 0);
        lcdData(topLeftSlot);
        lcdSetCursor(3, 1);
        lcdData(botRightSlot);
    }
    else
    {
        deletePixel(0, 0);
        deletePixel(3, 1);
        lcdSetCursor(0, 1);
        lcdData(botLeftSlot);
        lcdSetCursor(3, 0);
        lcdData(topRightSlot);
    }

    toggle = !toggle;
    prevAnimTime = now;
}

void drawBarLevels()
{
    lcdSetCursor(6, 0);
    lcdData('0' + fedLvl);
    drawFoodIcon();

    lcdSetCursor(10, 0);
    lcdData('0' + loveLvl);
    drawHappyIcon();

    lcdSetCursor(14, 0);
    lcdData('0' + healthLvl);
    drawHeart();
}

void drawIdle()
{
    int64_t now = millis();
    int64_t blinkInterval = catBlink ? BLINK_CLOSED_MS : BLINK_OPEN_MS;

    if (now - prevBlinkTime > blinkInterval)
    {
        catBlink = !catBlink;
        setCatBlink(catBlink);
        prevBlinkTime = now;
    }

    if (now - prevMoveTime > IDLE_WALK_MS)
    {
        if (catColIdle >= IDLE_MAX_COL)
            movingRight = false;
        else if (catColIdle == 0)
            movingRight = true;

        if (movingRight)
        {
            deletePixel(catColIdle, 0);
            deletePixel(catColIdle, 1);
            catColIdle++;
        }
        else
        {
            deletePixel(catColIdle + 1, 0);
            deletePixel(catColIdle + 1, 1);
            catColIdle--;
        }

        drawCat2x2(catColIdle);
        prevMoveTime = now;
    }

    drawBarLevels();
}

void drawSadCat(bool reset)
{
    if (!reset)
        return;

    drawCat2x2(1);
    deletePixel(3, 0);
    deletePixel(3, 1);
}

void drawHappyCat(bool reset)
{
    drawCornerAnim(reset, 4, 5, 5, 4);
}

void drawLovedCat(bool reset)
{
    drawCornerAnim(reset, 5, 4, 4, 5);
}

void drawDeadCat(bool reset)
{
    static int64_t prevAnimTime = 0;
    static uint8_t frame = 0;
    int64_t now = millis();

    if (reset)
    {
        drawCat2x2(0);
        frame = 0;
        prevAnimTime = now;
        return;
    }

    if (now - prevAnimTime < DEAD_HALO_MS)
        return;

    frame ^= 1;
    lcdSetCursor(0, 0);
    lcdData(frame == 0 ? 0 : 4);
    lcdSetCursor(1, 0);
    lcdData(frame == 0 ? 1 : 5);
    prevAnimTime = now;
}

void drawScore()
{
    char buf[17];
    snprintf(buf, sizeof(buf), "SCORE:%-4d", score);
    lcdSetCursor(2, 1);
    lcdPrint(buf);
}

void drawSleepingCat(bool reset)
{
    static int64_t prevAnimTime = 0;
    static uint8_t step = 0;
    int64_t now = millis();

    if (reset)
    {
        drawCat2x2(0);
        deletePixel(3, 0);
        deletePixel(3, 1);
        step = 0;
        prevAnimTime = 0;
    }

    if (now - prevAnimTime < SLEEP_ZZZ_MS)
        return;

    if (step == 0)
    {
        deletePixel(3, 0);
        lcdSetCursor(3, 1);
        lcdData(4);
    }
    else if (step == 1)
    {
        lcdSetCursor(3, 0);
        lcdData(5);
        lcdSetCursor(3, 1);
        lcdData(4);
    }
    else if (step == 2)
    {
        lcdSetCursor(3, 0);
        lcdData(5);
        deletePixel(3, 1);
    }
    else
    {
        deletePixel(3, 0);
        deletePixel(3, 1);
    }

    step = (step + 1) % 4;
    prevAnimTime = now;
}

static void renderOutcomeHeader(bool stateChanged, OutcomeMood mood, const char *text)
{
    if (!stateChanged)
        return;

    loadOutcomeSprites(mood);
    lcdSetCursor(5, 0);
    lcdPrint(text);
}

static void renderTaskScreen(bool stateChanged, bool &prevEatingStarted)
{
    if (stateChanged)
        prevEatingStarted = false;

    if (currentTask == TASK_HUNGRY_ID && eatingGameStarted)
    {
        if (!prevEatingStarted)
        {
            lcdClear();
            eatingGameInitDisplay();
            prevEatingStarted = true;
        }
        eatingGameRender();
        return;
    }

    if (stateChanged)
    {
        lcdClear();
        loadTimerSprites();
        lcdSetCursor(0, 0);
        lcdPrint(tasks[currentTask].nume);
        if (tasks[currentTask].needsUltrasonic)
        {
            char buf[8];
            snprintf(buf, sizeof(buf), "%dcm", targetDist);
            lcdPrint(buf);
        }
    }

    int64_t total = (currentTask == TASK_HUNGRY_ID) ? EATING_PREP_TIME : taskTime;
    int64_t remaining = total - (millis() - taskStartTime);
    drawTimerBar(remaining, total);
}

static void renderGameOverScreen(bool stateChanged)
{
    if (stateChanged)
    {
        lcdClear();
        loadGameOverSprites();

        lcdSetCursor(3, 0);
        lcdPrint("GAME OVER");
        lcdSetCursor(14, 0);
        lcdData(6);

        char raw[32];
        snprintf(raw, sizeof(raw), "S:%d B:%d", score, bestScore);
        char buf[14];
        snprintf(buf, sizeof(buf), "%-13.13s", raw);
        lcdSetCursor(3, 1);
        lcdPrint(buf);
    }

    drawDeadCat(stateChanged);
}

void updateDisplay()
{
    static bool prevEatingStarted = false;
    static int64_t prevSecShown = -1;

    int64_t now = millis();
    if (now - prevDisplayTime <= DISPLAY_REFRESH_MS)
        return;

    bool stateChanged = false;
    if (currentDisplayState != prevDisplayState)
    {
        stateChanged = true;
        lcdClear();
        prevDisplayState = currentDisplayState;
    }

    switch (currentDisplayState)
    {
    case IDLED:
        if (stateChanged)
        {
            loadIdleSprites();
            catBlink = false;
            prevBlinkTime = now;
            prevMoveTime = now;
            drawCat2x2(catColIdle);
        }
        drawIdle();
        break;

    case TASKD:
        renderTaskScreen(stateChanged, prevEatingStarted);
        break;

    case LOSINGD:
        renderOutcomeHeader(stateChanged, SAD, "Oh no...");
        drawSadCat(stateChanged);
        break;

    case LOVINGD:
        renderOutcomeHeader(stateChanged, LOVING, "Purr <3");
        drawLovedCat(stateChanged);
        break;

    case HAPPYD:
        renderOutcomeHeader(stateChanged, HAPPY, "Happy!");
        drawHappyCat(stateChanged);
        break;

    case SLEEPINGD:
        renderOutcomeHeader(stateChanged, SLEEPING, "Sleepy!");
        drawSleepingCat(stateChanged);
        break;

    case FED:
    {
        if (stateChanged)
        {
            lcdClear();
            lcdCreateChar(0, CAT_FED_1);
            lcdCreateChar(1, CAT_FED_2);
            lcdCreateChar(2, ICON_HEART);
        }
        uint8_t frame = ((millis() / FED_ANIM_MS) % 2 == 0) ? 0 : 1;
        lcdSetCursor(5, 0);
        lcdPrint("Yummy!");
        lcdSetCursor(6, 1);
        lcdData(frame);
        lcdSetCursor(8, 1);
        lcdData(frame == 0 ? 2 : ' ');
        break;
    }

    case GAME_OVERD:
        renderGameOverScreen(stateChanged);
        break;

    case RESULTSD:
        if (stateChanged)
        {
            loadIdleSprites();
            drawBarLevels();
            drawScore();
        }
        break;

    case CONFIRM_RESETD:
    {
        if (stateChanged)
        {
            lcdSetCursor(0, 0);
            lcdPrint("Reset bestscore?");
            prevSecShown = -1;
        }
        int64_t sec = confirmRemainingSec;
        if (sec != prevSecShown)
        {
            char line[17];
            snprintf(line, sizeof(line), "Press again (%llds)", sec);
            lcdSetCursor(0, 1);
            lcdPrint(line);
            prevSecShown = sec;
        }
        break;
    }

    case RESET_DONED:
        if (stateChanged)
        {
            lcdSetCursor(0, 0);
            lcdPrint("Best score");
            lcdSetCursor(0, 1);
            lcdPrint("reseted to 0!");
        }
        break;

    default:
        break;
    }

    prevDisplayTime = now;
}