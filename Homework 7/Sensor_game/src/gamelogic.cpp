#include "gamelogic.h"
#include "buzzer.h"
#include "display.h"
#include "eatinggame.h"
#include "hardware.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"

static constexpr uint32_t TASK_COUNT = 6;
static constexpr uint32_t NO_LAST_TASK = TASK_COUNT;

// Masti statistici
static constexpr uint8_t BIT_FED = 0b100;
static constexpr uint8_t BIT_LOVE = 0b010;
static constexpr uint8_t BIT_HEALTH = 0b001;

// Limite statistici
static constexpr int MAX_FED_LVL = 3;
static constexpr int MAX_LOVE_LVL = 4;
static constexpr int MAX_HEALTH_LVL = 4;

// Timpi taskuri si tranzitii (ms)
static constexpr int64_t DEFAULT_TASK_TIME_MS = 10000;
static constexpr int64_t MINIGAME_TASK_TIME_MS = 20000;
static constexpr int64_t MIN_TASK_TIME_MS = 5000;
static constexpr int64_t TIME_REDUCTION_MS = 250;
static constexpr int TASKS_PER_REDUCTION = 3;

static constexpr uint32_t IDLE_MIN_MS = 3000;
static constexpr uint32_t IDLE_EXTRA_MS = 2001;
static constexpr uint32_t IDLE_POLL_MS = 50;
static constexpr uint32_t OUTCOME_DELAY_MS = 2000;
static constexpr uint32_t GAME_OVER_DELAY_MS = 1000;
static constexpr uint32_t RESULTS_DELAY_MS = 2000;
static constexpr uint32_t RESULTS_MINIGAME_DELAY_MS = 2500;
static constexpr int64_t BITE_TO_FED_DELAY_MS = 400;

// Praguri senzori pentru taskuri
static constexpr int DARK_LIGHT_THRESHOLD = 1500;
static constexpr int BRIGHT_LIGHT_THRESHOLD = 3400;
static constexpr float SHAKE_ACCEL_SQ_THRESHOLD = 3.24f; // ~1.8g^2
static constexpr int64_t DIST_SAMPLE_MS = 50;
static constexpr float DIST_TOLERANCE_CM = 2.0f;
static constexpr int DIST_REQUIRED_HITS = 6;

// NVS best score
static constexpr const char *NVS_NAMESPACE = "game";
static constexpr const char *NVS_KEY_BEST = "best";

const TaskDef tasks[TASK_COUNT] = {
    {"I'm tired!",    0b001, 0b001, false, false},
    {"Nightmare! ",   0b011, 0b011, true,  false},
    {"I want light!", 0b010, 0b010, false, false},
    {"Pet me! ",      0b010, 0b010, true,  false},
    {"I'm bored!",    0b010, 0b010, false, false},
    {"I'm hungry!",   0b100, 0b101, false, true}
};

static const int taskPoints[TASK_COUNT] = {5, 12, 5, 8, 7, 20};
static const int taskPenalties[TASK_COUNT] = {5, 8, 5, 6, 5, 10};
static const int64_t baseTaskTimes[TASK_COUNT] = {
    8000,  // I'm tired!
    10000, // Nightmare!
    8000,  // I want light!
    10000, // Pet me!
    8000,  // I'm bored!
    15000  // I'm hungry! (suprascris de MINIGAME_TASK_TIME_MS)
};

// Stare globala joc
volatile GameState currentGameState = IDLE;
volatile LoseState currentLosingState = NO_FED;
bool isRunning = false;
volatile uint32_t currentTask = 0;
volatile bool eatingGameStarted = false;
volatile bool resultTask = false;

volatile int score = 0;
volatile int bestScore = 0;
volatile int fedLvl = MAX_FED_LVL;
volatile int loveLvl = MAX_LOVE_LVL;
volatile int healthLvl = MAX_HEALTH_LVL;
volatile int64_t confirmRemainingSec = 0;

int64_t taskTime = DEFAULT_TASK_TIME_MS;
int64_t taskStartTime = 0;
volatile int targetDist = 0;
volatile int lightValue = 0;
volatile float distance = 0.0f;
ImuData imuValues = {};

// Stare interna logica
static uint32_t lastTask = NO_LAST_TASK;
static int consecutiveCount = 0;
static int successfulTasks = 0;
static int64_t prevDistTime = 0;
static int goodDistCount = 0;
static bool eatingWinPending = false;
static int64_t eatingWinTime = 0;
static volatile bool gameResetRequested = false;

static int minVal(int a, int b)
{
    return (a <= b) ? a : b;
}

static int64_t maxVal(int64_t a, int64_t b)
{
    return (a >= b) ? a : b;
}

int64_t millis()
{
    return esp_timer_get_time() / 1000;
}

static int64_t calculateTaskTime(uint32_t task)
{
    if (task == TASK_HUNGRY_ID)
        return MINIGAME_TASK_TIME_MS;

    int64_t reductions = (successfulTasks / TASKS_PER_REDUCTION) * TIME_REDUCTION_MS;
    return maxVal(baseTaskTimes[task] - reductions, MIN_TASK_TIME_MS);
}

static int calculateTimeBonus(int basePoints, int64_t remainingTime, int64_t totalTime)
{
    if (totalTime <= 0)
        return 0;

    int64_t remainingPercent = (remainingTime * 100) / totalTime;
    int bonusPercent = 0;

    if (remainingPercent >= 70)
        bonusPercent = 50;
    else if (remainingPercent >= 40)
        bonusPercent = 30;
    else if (remainingPercent >= 15)
        bonusPercent = 15;

    return (basePoints * bonusPercent + 50) / 100;
}

static void finishTask(bool won, DisplayState displayState)
{
    resultTask = won;
    currentGameState = OUTCOME;
    currentDisplayState = displayState;
}

static void updateTiredTask()
{
    if (lightValue < DARK_LIGHT_THRESHOLD)
        finishTask(true, SLEEPINGD);
}

static void updateNightmareTask()
{
    if (lightValue > BRIGHT_LIGHT_THRESHOLD && validateDist(distance))
        finishTask(true, LOVINGD);
}

static void updateLightTask()
{
    if (lightValue > BRIGHT_LIGHT_THRESHOLD)
        finishTask(true, HAPPYD);
}

static void updatePetTask()
{
    if (validateDist(distance))
        finishTask(true, LOVINGD);
}

static void updateBoredTask()
{
    float accelSq =
        imuValues.accelX * imuValues.accelX +
        imuValues.accelY * imuValues.accelY +
        imuValues.accelZ * imuValues.accelZ;

    if (accelSq > SHAKE_ACCEL_SQ_THRESHOLD)
        finishTask(true, HAPPYD);
}

static void updateHungryTask()
{
    int64_t now = millis();

    if (!eatingGameStarted)
    {
        if (now - taskStartTime >= EATING_PREP_TIME)
        {
            eatingGameReset();
            eatingGameStarted = true;
        }
        return;
    }

    if (eatingWinPending)
    {
        if (now - eatingWinTime >= BITE_TO_FED_DELAY_MS)
        {
            eatingWinPending = false;
            finishTask(true, FED);
            buzzerPlay(BUZZER_EATING);
        }
        return;
    }

    if (now - taskStartTime >= EATING_PREP_TIME + taskTime)
    {
        finishTask(false, LOSINGD);
        return;
    }

    EatingGameStatus res = eatingGameUpdate(imuValues);
    if (res == EATING_WON)
    {
        eatingWinPending = true;
        eatingWinTime = now;
    }
    else if (res == EATING_LOST)
    {
        finishTask(false, LOSINGD);
    }
}

static void calculateTaskScore()
{
    if (resultTask)
    {
        int64_t elapsedTime = millis() - taskStartTime;
        if (currentTask == TASK_HUNGRY_ID)
            elapsedTime = maxVal(elapsedTime - EATING_PREP_TIME, 0);

        int64_t remainingTime = maxVal(taskTime - elapsedTime, 0);
        int basePoints = taskPoints[currentTask];
        int bonus = calculateTimeBonus(basePoints, remainingTime, taskTime);

        score += basePoints + bonus;
        successfulTasks++;

        if (score > bestScore)
        {
            bestScore = score;
            saveBestScore();
        }
    }
    else
    {
        score = maxVal(score - taskPenalties[currentTask], 0);
    }
}

static bool triggerGameOverIfZero(int level, LoseState loseState)
{
    if (level > 0)
        return false;

    currentLosingState = loseState;
    currentDisplayState = LOSINGD;
    vTaskDelay(pdMS_TO_TICKS(GAME_OVER_DELAY_MS));
    currentGameState = GAME_OVER;
    return true;
}

void initBestScore()
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    loadBestScore();
}

void loadBestScore()
{
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK)
        return;

    uint32_t value = 0;
    if (nvs_get_u32(handle, NVS_KEY_BEST, &value) == ESP_OK)
        bestScore = value;

    nvs_close(handle);
}

void saveBestScore()
{
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK)
        return;

    nvs_set_u32(handle, NVS_KEY_BEST, bestScore);
    nvs_commit(handle);
    nvs_close(handle);
}

void resetBestScore()
{
    bestScore = 0;
    saveBestScore();
}

void choseTask()
{
    uint32_t newTask;

    do
    {
        newTask = esp_random() % TASK_COUNT;

        // Dupa 2 aparitii la rand, scade sansa la 25%
        if (newTask == lastTask && consecutiveCount >= 2)
        {
            if (esp_random() % 100 >= 25)
                continue;
        }

        break;
    } while (true);

    if (newTask == lastTask)
        consecutiveCount++;
    else
    {
        lastTask = newTask;
        consecutiveCount = 1;
    }

    currentTask = newTask;
    taskTime = calculateTaskTime(currentTask);

    eatingGameStarted = false;
    eatingWinPending = false;
    goodDistCount = 0;
    prevDistTime = 0;

    if (tasks[currentTask].needsUltrasonic)
        targetDist = 5 + (esp_random() % 20);
}

bool validateDist(float distanta)
{
    float dif = (distanta >= targetDist)
                    ? distanta - targetDist
                    : targetDist - distanta;

    int64_t now = millis();
    if (now - prevDistTime >= DIST_SAMPLE_MS)
    {
        goodDistCount = (dif <= DIST_TOLERANCE_CM) ? (goodDistCount + 1) : 0;
        prevDistTime = now;
    }

    return goodDistCount >= DIST_REQUIRED_HITS;
}

void updateTaskLogic()
{
    if (currentTask != TASK_HUNGRY_ID && millis() - taskStartTime >= taskTime)
    {
        finishTask(false, LOSINGD);
        return;
    }

    switch (currentTask)
    {
    case 0: updateTiredTask(); break;
    case 1: updateNightmareTask(); break;
    case 2: updateLightTask(); break;
    case 3: updatePetTask(); break;
    case 4: updateBoredTask(); break;
    case 5: updateHungryTask(); break;
    default: break;
    }
}

void requestGameReset()
{
    gameResetRequested = true;
}

void resetGame()
{
    cancelResetUi();
    gameResetRequested = false;

    isRunning = true;
    currentGameState = IDLE;
    currentDisplayState = IDLED;

    score = 0;
    fedLvl = MAX_FED_LVL;
    loveLvl = MAX_LOVE_LVL;
    healthLvl = MAX_HEALTH_LVL;

    taskTime = DEFAULT_TASK_TIME_MS;
    successfulTasks = 0;
    lastTask = NO_LAST_TASK;
    consecutiveCount = 0;

    eatingGameStarted = false;
    eatingWinPending = false;
    goodDistCount = 0;
    prevDistTime = 0;
    prevDisplayState = NONE;
}

void updateGameLogic()
{
    if (gameResetRequested)
    {
        resetGame();
        buzzerPlay(BUZZER_STARTUP);
        return;
    }

    switch (currentGameState)
    {
    case IDLE:
    {
        choseTask();

        uint32_t idleTime = IDLE_MIN_MS + (esp_random() % IDLE_EXTRA_MS);
        uint32_t waited = 0;
        while ((waited < idleTime || isResetUiActive()) && !gameResetRequested)
        {
            vTaskDelay(pdMS_TO_TICKS(IDLE_POLL_MS));
            if (!isResetUiActive())
                waited += IDLE_POLL_MS;
        }

        if (gameResetRequested)
            return;

        taskStartTime = millis();
        currentGameState = TASK;
        currentDisplayState = IDLED;
        break;
    }

    case TASK:
        currentDisplayState = TASKD;
        updateTaskLogic();
        break;

    case OUTCOME:
    {
        calculateTaskScore();

        uint8_t mask = resultTask ? tasks[currentTask].get : tasks[currentTask].lose;
        int delta = resultTask ? 1 : -1;

        if (mask & BIT_FED)
            fedLvl += delta;
        if (mask & BIT_LOVE)
            loveLvl += delta;
        if (mask & BIT_HEALTH)
            healthLvl += delta;

        // Limitam doar maximul; <= 0 declanseaza GAME_OVER in RESULTS
        fedLvl = minVal(fedLvl, MAX_FED_LVL);
        loveLvl = minVal(loveLvl, MAX_LOVE_LVL);
        healthLvl = minVal(healthLvl, MAX_HEALTH_LVL);

        goodDistCount = 0;
        vTaskDelay(pdMS_TO_TICKS(OUTCOME_DELAY_MS));
        currentGameState = RESULTS;
        break;
    }

    case RESULTS:
    {
        if (triggerGameOverIfZero(fedLvl, NO_FED) ||
            triggerGameOverIfZero(loveLvl, NO_LOVE) ||
            triggerGameOverIfZero(healthLvl, NO_HEALTH))
            break;

        currentDisplayState = RESULTSD;
        uint32_t delayMs = (currentTask == TASK_HUNGRY_ID) ? RESULTS_MINIGAME_DELAY_MS : RESULTS_DELAY_MS;
        vTaskDelay(pdMS_TO_TICKS(delayMs));

        currentGameState = IDLE;
        currentDisplayState = IDLED;
        break;
    }

    case GAME_OVER:
        if (!isResetUiActive())
            currentDisplayState = GAME_OVERD;
        isRunning = false;
        break;

    default:
        break;
    }
}

void readSensors()
{
    lightValue = readPhotosensor();
    readImu(imuValues);

    if (tasks[currentTask].needsUltrasonic && !measureDistanceCm(distance))
        distance = -1.0f;
}