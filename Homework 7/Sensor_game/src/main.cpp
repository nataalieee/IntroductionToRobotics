#include "buzzer.h"
#include "config.h"
#include "display.h"
#include "gamelogic.h"
#include "hardware.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Perioade taskuri (ms)
static constexpr uint32_t SENSOR_PERIOD_MS = 30;
static constexpr uint32_t LOGIC_PERIOD_MS = 30;
static constexpr uint32_t DISPLAY_PERIOD_MS = 30;
static constexpr uint32_t BUZZER_PERIOD_MS = 10;
static constexpr uint32_t BUTTON_PERIOD_MS = 10;
static constexpr uint32_t LOG_PERIOD_MS = 500;

// Stive si prioritati FreeRTOS
static constexpr uint32_t STACK_LARGE = 4096;
static constexpr uint32_t STACK_MEDIUM = 3072;
static constexpr UBaseType_t PRIO_LOGIC = 4;
static constexpr UBaseType_t PRIO_SENSOR = 3;
static constexpr UBaseType_t PRIO_DISPLAY = 2;
static constexpr UBaseType_t PRIO_IO = 1;

void sensorTask(void *pvParameters)
{
    while (true)
    {
        readSensors();
        vTaskDelay(pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}

void gameLogicTask(void *pvParameters)
{
    while (true)
    {
        updateGameLogic();
        vTaskDelay(pdMS_TO_TICKS(LOGIC_PERIOD_MS));
    }
}

void displayTask(void *pvParameters)
{
    while (true)
    {
        updateDisplay();
        vTaskDelay(pdMS_TO_TICKS(DISPLAY_PERIOD_MS));
    }
}

void buzzerTask(void *pvParameters)
{
    while (true)
    {
        buzzerSyncWithGameState();
        buzzerUpdate();
        vTaskDelay(pdMS_TO_TICKS(BUZZER_PERIOD_MS));
    }
}

void buttonTask(void *pvParameters)
{
    while (true)
    {
        updateResetButton();
        updateResetGameButton();
        vTaskDelay(pdMS_TO_TICKS(BUTTON_PERIOD_MS));
    }
}

extern "C" void app_main(void)
{
    configLcd();
    configUltrasonicSensor();
    configImu();
    configPhotosensor();
    configPot();
    configBuzzer();
    configButton();
    initBestScore();

    ESP_LOGI(TAG, "Tamagotchi pornit.");

    resetGame();
    buzzerPlay(BUZZER_STARTUP);

    xTaskCreate(sensorTask, "SensorTask", STACK_LARGE, nullptr, PRIO_SENSOR, nullptr);
    xTaskCreate(gameLogicTask, "GameLogicTask", STACK_LARGE, nullptr, PRIO_LOGIC, nullptr);
    xTaskCreate(displayTask, "DisplayTask", STACK_MEDIUM, nullptr, PRIO_DISPLAY, nullptr);
    xTaskCreate(buzzerTask, "BuzzerTask", STACK_MEDIUM, nullptr, PRIO_IO, nullptr);
    xTaskCreate(buttonTask, "ButtonTask", STACK_MEDIUM, nullptr, PRIO_IO, nullptr);

    while (true)
    {
        logAllSensors();
        vTaskDelay(pdMS_TO_TICKS(LOG_PERIOD_MS));
    }
}