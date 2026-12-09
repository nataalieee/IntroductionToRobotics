#pragma once
#include <cstdint>
#include "gamelogic.h"

enum DisplayState
{
    IDLED,
    TASKD,
    LOSINGD,
    LOVINGD,
    SLEEPINGD,
    FED,
    HAPPYD,
    RESULTSD,
    EATING_GAMED,
    GAME_OVERD,
    CONFIRM_RESETD,
    RESET_DONED,
    NONE
};

extern volatile DisplayState currentDisplayState;
extern volatile DisplayState prevDisplayState;

// Nivel jos LCD
void lcdWriteNibble(uint8_t value);
void lcdWriteByte(uint8_t value, bool data);
void lcdCommand(uint8_t command);
void lcdClear();
void lcdData(uint8_t value);
void lcdSetCursor(uint8_t column, uint8_t row);
void lcdPrint(const char *text);
void lcdCreateChar(uint8_t slot, const uint8_t pattern[8]);

// Ecrane si animatii
void drawBarLevels();
void drawIdle();
void drawSadCat(bool reset = false);
void drawHappyCat(bool reset = false);
void drawLovedCat(bool reset = false);
void drawScore();
void drawDeadCat(bool reset = false);
void drawSleepingCat(bool reset = false);
void updateDisplay();