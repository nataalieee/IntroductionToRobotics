#include "hardware.h"
#include "display.h"
#include "gamelogic.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"

// Ultrasonic
static constexpr uint32_t TRIG_SETTLE_US = 2;
static constexpr uint32_t TRIG_PULSE_US = 10;
static constexpr float SOUND_CM_PER_US = 0.0343f;
static constexpr float MIN_VALID_DIST_CM = 2.0f;
static constexpr float MAX_VALID_DIST_CM = 400.0f;

// I2C / IMU
static constexpr int I2C_TIMEOUT_MS = 100;
static constexpr float ACCEL_LSB_PER_G = 16384.0f;
static constexpr float GYRO_LSB_PER_DPS = 131.0f;

const char *TAG = "TAMAGOTCHI";

i2c_master_bus_handle_t i2cBus = nullptr;
i2c_master_dev_handle_t mpu = nullptr;
adc_oneshot_unit_handle_t adc1Handle = nullptr;

struct DebouncedButton
{
    gpio_num_t pin;
    bool initialized;
    int lastRawState;
    int stableState;
    int64_t lastChangeMs;
};

static DebouncedButton resetScoreBtn = {RESET_BTN_PIN, false, 1, 1, 0};
static DebouncedButton resetGameBtn = {RESET_GAME_BTN_PIN, false, 1, 1, 0};

static volatile bool waitingForResetConfirmation = false;
static volatile bool showingResetDone = false;
static int64_t resetQuestionTime = 0;
static int64_t resetDoneTime = 0;

static int16_t combineBytes(uint8_t high, uint8_t low)
{
    return (high << 8) | low;
}

static bool waitForEchoLevel(int level, int64_t timeoutUs)
{
    int64_t start = esp_timer_get_time();
    while (gpio_get_level(ECHO_PIN) != level)
    {
        if (esp_timer_get_time() - start > timeoutUs)
            return false;
    }
    return true;
}

static void initPullupButton(DebouncedButton &btn)
{
    gpio_config_t config = {};
    config.pin_bit_mask = 1ULL << btn.pin;
    config.mode = GPIO_MODE_INPUT;
    config.pull_up_en = GPIO_PULLUP_ENABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&config));

    btn.lastRawState = 1;
    btn.stableState = 1;
    btn.lastChangeMs = millis();
    btn.initialized = true;
}

static bool pollButtonPressed(DebouncedButton &btn, int64_t now)
{
    if (!btn.initialized)
        return false;

    int rawState = gpio_get_level(btn.pin);
    if (rawState != btn.lastRawState)
    {
        btn.lastRawState = rawState;
        btn.lastChangeMs = now;
    }

    if (now - btn.lastChangeMs >= RESET_DEBOUNCE_MS && btn.stableState != btn.lastRawState)
    {
        btn.stableState = btn.lastRawState;
        return btn.stableState == 0;
    }

    return false;
}

static DisplayState baseDisplayForCurrentState()
{
    return (currentGameState == GAME_OVER) ? GAME_OVERD : IDLED;
}

bool measureDistanceCm(volatile float &distanceCm)
{
    if (gpio_get_level(ECHO_PIN) == 1)
        return false;

    gpio_set_level(TRIG_PIN, 0);
    esp_rom_delay_us(TRIG_SETTLE_US);
    gpio_set_level(TRIG_PIN, 1);
    esp_rom_delay_us(TRIG_PULSE_US);
    gpio_set_level(TRIG_PIN, 0);

    if (!waitForEchoLevel(1, ECHO_TIMEOUT_US))
        return false;

    int64_t pulseStart = esp_timer_get_time();
    if (!waitForEchoLevel(0, ECHO_TIMEOUT_US))
        return false;

    int64_t durationUs = esp_timer_get_time() - pulseStart;
    distanceCm = durationUs * SOUND_CM_PER_US / 2.0f;
    return distanceCm >= MIN_VALID_DIST_CM && distanceCm <= MAX_VALID_DIST_CM;
}

esp_err_t writeRegister(uint8_t reg, uint8_t value)
{
    uint8_t data[2] = {reg, value};
    return i2c_master_transmit(mpu, data, sizeof(data), I2C_TIMEOUT_MS);
}

esp_err_t readRegisters(uint8_t reg, uint8_t *data, size_t length)
{
    return i2c_master_transmit_receive(mpu, &reg, 1, data, length, I2C_TIMEOUT_MS);
}

bool readImu(ImuData &out)
{
    uint8_t data[14];
    if (readRegisters(ACCEL_XOUT_H, data, sizeof(data)) != ESP_OK)
        return false;

    out.accelX = combineBytes(data[0], data[1]) / ACCEL_LSB_PER_G;
    out.accelY = combineBytes(data[2], data[3]) / ACCEL_LSB_PER_G;
    out.accelZ = combineBytes(data[4], data[5]) / ACCEL_LSB_PER_G;

    out.gyroX = combineBytes(data[8], data[9]) / GYRO_LSB_PER_DPS;
    out.gyroY = combineBytes(data[10], data[11]) / GYRO_LSB_PER_DPS;
    out.gyroZ = combineBytes(data[12], data[13]) / GYRO_LSB_PER_DPS;
    return true;
}

void ensureAdc1Initialized()
{
    if (adc1Handle != nullptr)
        return;

    adc_oneshot_unit_init_cfg_t unitConfig = {};
    unitConfig.unit_id = ADC_UNIT_1;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unitConfig, &adc1Handle));
}

int readPhotosensor()
{
    int val = 0;
    ESP_ERROR_CHECK(adc_oneshot_read(adc1Handle, LDR_CHANNEL, &val));
    return val;
}

int readPotentiometer()
{
    int val = 0;
    ESP_ERROR_CHECK(adc_oneshot_read(adc1Handle, POT_CHANNEL, &val));
    return val;
}

bool isResetButtonPressed()
{
    return gpio_get_level(RESET_BTN_PIN) == 0;
}

bool isResetGameButtonPressed()
{
    return gpio_get_level(RESET_GAME_BTN_PIN) == 0;
}

bool isResetUiActive()
{
    return waitingForResetConfirmation || showingResetDone;
}

void cancelResetUi()
{
    waitingForResetConfirmation = false;
    showingResetDone = false;
    confirmRemainingSec = 0;
}

void initResetButton()
{
    initPullupButton(resetScoreBtn);
    cancelResetUi();
}

void initResetGameButton()
{
    initPullupButton(resetGameBtn);
}

void updateResetButton()
{
    int64_t now = millis();
    bool buttonPressed = pollButtonPressed(resetScoreBtn, now);

    if (waitingForResetConfirmation)
    {
        int64_t remainingMs = RESET_CONFIRM_TIMEOUT_MS - (now - resetQuestionTime);
        if (remainingMs <= 0)
        {
            waitingForResetConfirmation = false;
            confirmRemainingSec = 0;
            if (currentGameState == IDLE || currentGameState == GAME_OVER)
                currentDisplayState = baseDisplayForCurrentState();
        }
        else
        {
            confirmRemainingSec = (remainingMs + 999) / 1000;
        }
    }

    if (showingResetDone && now - resetDoneTime >= RESET_DONE_DISPLAY_MS)
    {
        showingResetDone = false;
        if (currentGameState == IDLE || currentGameState == GAME_OVER)
            currentDisplayState = baseDisplayForCurrentState();
    }

    if (!buttonPressed)
        return;

    if (currentGameState != IDLE && currentGameState != GAME_OVER)
        return;

    if (!waitingForResetConfirmation)
    {
        showingResetDone = false;
        waitingForResetConfirmation = true;
        resetQuestionTime = now;
        confirmRemainingSec = (RESET_CONFIRM_TIMEOUT_MS + 999) / 1000;
        currentDisplayState = CONFIRM_RESETD;
        return;
    }

    resetBestScore();
    waitingForResetConfirmation = false;
    confirmRemainingSec = 0;
    showingResetDone = true;
    resetDoneTime = now;
    currentDisplayState = RESET_DONED;
}

void updateResetGameButton()
{
    if (!pollButtonPressed(resetGameBtn, millis()))
        return;

    if (currentGameState != GAME_OVER)
        return;

    cancelResetUi();
    requestGameReset();
}

void logAllSensors()
{
    float distanceCm = 0.0f;
    if (measureDistanceCm(distanceCm))
        ESP_LOGI(TAG, "Ultrasonic: %.1f cm", distanceCm);
    else
        ESP_LOGW(TAG, "Ultrasonic: citire invalida (ultima valoare: %.1f cm)", distanceCm);

    ImuData imu = {};
    if (readImu(imu))
    {
        ESP_LOGI(TAG, "Accel [g]: X=%.2f Y=%.2f Z=%.2f | Gyro [deg/s]: X=%.1f Y=%.1f Z=%.1f",
                 imu.accelX, imu.accelY, imu.accelZ,
                 imu.gyroX, imu.gyroY, imu.gyroZ);
    }
    else
    {
        ESP_LOGW(TAG, "IMU: eroare I2C");
    }

    ESP_LOGI(TAG, "LDR (raw): %d | Potentiometru (raw): %d", readPhotosensor(), readPotentiometer());
}