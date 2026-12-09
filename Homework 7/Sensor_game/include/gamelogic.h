#pragma once
#include <cstdint>
#include "hardware.h"

enum GameState
{
    IDLE,
    TASK,
    OUTCOME,
    RESULTS,
    GAME_OVER
};

enum LoseState
{
    NO_FED,
    NO_LOVE,
    NO_HEALTH
};

struct TaskDef
{
    const char *nume; // max 16 caractere ca sa incapa pe un rand LCD
    uint8_t get;      // bit 2: Fed, bit 1: Love, bit 0: Health
    uint8_t lose;
    bool needsUltrasonic;
    bool isMinigame;
};

static constexpr uint32_t TASK_HUNGRY_ID = 5;

extern const TaskDef tasks[6];

// Stare joc
extern volatile GameState currentGameState;
extern volatile LoseState currentLosingState;
extern bool isRunning;
extern volatile uint32_t currentTask;
extern volatile bool eatingGameStarted;
extern volatile bool resultTask;

// Scor si statistici
extern volatile int score;
extern volatile int bestScore;
extern volatile int fedLvl;
extern volatile int loveLvl;
extern volatile int healthLvl;
extern volatile int64_t confirmRemainingSec;

// Timere si senzori
extern int64_t taskTime;
extern int64_t taskStartTime;
extern volatile int targetDist;
extern volatile int lightValue;
extern volatile float distance;
extern ImuData imuValues;

int64_t millis();
void initBestScore();
void loadBestScore();
void saveBestScore();
void resetBestScore();

void choseTask();
bool validateDist(float distanta);
void updateTaskLogic();
void requestGameReset();
void resetGame();
void updateGameLogic();
void readSensors();