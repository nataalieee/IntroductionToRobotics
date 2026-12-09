#pragma once
#include <cstdint>

enum BuzzerSound
{
    BUZZER_NONE = 0,
    BUZZER_STARTUP,
    BUZZER_TASK_ALERT,
    BUZZER_NIGHTMARE,
    BUZZER_TIME_LOW,
    BUZZER_SLEEP,
    BUZZER_LOVE,
    BUZZER_HAPPY,
    BUZZER_EAT_BITE,
    BUZZER_EATING,
    BUZZER_BOMB_HIT,
    BUZZER_SAD,
    BUZZER_GAME_OVER,
    BUZZER_UI_BEEP,
    BUZZER_SCORE_RESET
};

void buzzerInit();
void buzzerPlay(BuzzerSound sound);
void buzzerStop();
void buzzerSyncWithGameState();
void buzzerUpdate();