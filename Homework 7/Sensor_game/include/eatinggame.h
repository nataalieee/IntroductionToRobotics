#pragma once
#include <cstdint>
#include "gamelogic.h"
#include "hardware.h"

enum EatingGameStatus
{
    EATING_RUNNING,
    EATING_WON,
    EATING_LOST
};

static constexpr int EATING_PREP_TIME = 2000;

extern volatile bool eatingGameStarted;

void eatingGameReset();
void eatingGameInitDisplay();
EatingGameStatus eatingGameUpdate(const ImuData &imu);
void eatingGameRender();
void eatingGameShiftTimers(int64_t deltaMs);