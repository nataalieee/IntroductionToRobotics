#pragma once
#include <cstddef>
#include <cstdint>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"

extern const char *TAG;

// LCD 16x2 (4-bit)
constexpr gpio_num_t LCD_RS = GPIO_NUM_23;
constexpr gpio_num_t LCD_E = GPIO_NUM_22;
constexpr gpio_num_t LCD_DATA[4] = {
    GPIO_NUM_21, // D4
    GPIO_NUM_19, // D5
    GPIO_NUM_18, // D6
    GPIO_NUM_17  // D7
};

// Senzor Ultrasonic HC-SR04
constexpr gpio_num_t TRIG_PIN = GPIO_NUM_14;
constexpr gpio_num_t ECHO_PIN = GPIO_NUM_27;
constexpr int64_t ECHO_TIMEOUT_US = 8000;

// IMU MPU6050 (I2C)
constexpr gpio_num_t SDA_PIN = GPIO_NUM_25;
constexpr gpio_num_t SCL_PIN = GPIO_NUM_26;
constexpr uint8_t MPU_ADDR = 0x68;
constexpr uint8_t WHO_AM_I = 0x75;
constexpr uint8_t PWR_MGMT_1 = 0x6B;
constexpr uint8_t ACCEL_CONFIG = 0x1C;
constexpr uint8_t GYRO_CONFIG = 0x1B;
constexpr uint8_t ACCEL_XOUT_H = 0x3B;

// Senzori analogici (ADC1)
constexpr adc_channel_t LDR_CHANNEL = ADC_CHANNEL_6; // GPIO 34
constexpr adc_channel_t POT_CHANNEL = ADC_CHANNEL_7; // GPIO 35

// Buzzer pasiv (LEDC PWM)
constexpr gpio_num_t BUZZER_PIN = GPIO_NUM_32;

// Butoane (pull-up intern, activ LOW)
constexpr gpio_num_t RESET_BTN_PIN = GPIO_NUM_33;      // Reset Best Score
constexpr gpio_num_t RESET_GAME_BTN_PIN = GPIO_NUM_16; // Reset Game (doar in GAME_OVER)

constexpr int64_t RESET_DEBOUNCE_MS = 40;
constexpr int64_t RESET_CONFIRM_TIMEOUT_MS = 5000;
constexpr int64_t RESET_DONE_DISPLAY_MS = 1500;

struct ImuData
{
    float accelX, accelY, accelZ;
    float gyroX, gyroY, gyroZ;
};

// Handle-uri globale periferice
extern i2c_master_bus_handle_t i2cBus;
extern i2c_master_dev_handle_t mpu;
extern adc_oneshot_unit_handle_t adc1Handle;

bool measureDistanceCm(volatile float &distanceCm);
esp_err_t writeRegister(uint8_t reg, uint8_t value);
esp_err_t readRegisters(uint8_t reg, uint8_t *data, size_t length);
bool readImu(ImuData &out);

void ensureAdc1Initialized();
int readPhotosensor();
int readPotentiometer();

bool isResetButtonPressed();
bool isResetGameButtonPressed();
bool isResetUiActive();
void cancelResetUi();
void initResetButton();
void updateResetButton();
void initResetGameButton();
void updateResetGameButton();

void logAllSensors();