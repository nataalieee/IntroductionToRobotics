#pragma once
#include "hardware.h"
#include "display.h"
#include "buzzer.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// LCD (HD44780, 4-bit)
static constexpr int LCD_DATA_PINS_COUNT = 4;
static constexpr uint32_t LCD_POWER_ON_DELAY_MS = 50;
static constexpr uint32_t LCD_RESET_STEP_MS = 5;
static constexpr uint32_t LCD_NIBBLE_DELAY_US = 200;
static constexpr uint32_t LCD_CLEAR_DELAY_MS = 5;

static constexpr uint8_t LCD_INIT_8BIT_SEQ = 0x03;
static constexpr uint8_t LCD_INIT_4BIT_SEQ = 0x02;
static constexpr uint8_t LCD_CMD_FUNCTION_4BIT = 0x28; // 4-bit, 2 linii, 5x8
static constexpr uint8_t LCD_CMD_DISPLAY_ON = 0x0C;    // display ON, cursor OFF
static constexpr uint8_t LCD_CMD_ENTRY_MODE = 0x06;    // cursor dreapta
static constexpr uint8_t LCD_CMD_CLEAR = 0x01;

// IMU (MPU6050)
static constexpr i2c_port_t IMU_I2C_PORT = I2C_NUM_0;
static constexpr uint8_t IMU_GLITCH_IGNORE_CNT = 7;
static constexpr bool IMU_INTERNAL_PULLUP = true;
static constexpr i2c_addr_bit_len_t IMU_ADDR_LEN = I2C_ADDR_BIT_LEN_7;
static constexpr uint32_t IMU_SCL_SPEED_HZ = 100000;
static constexpr uint8_t IMU_EXPECTED_WHO_AM_I = 0x68;
static constexpr uint8_t IMU_WAKE_VAL = 0x00;
static constexpr uint8_t IMU_ACCEL_2G = 0x00;
static constexpr uint8_t IMU_GYRO_250DPS = 0x00;
static constexpr uint32_t IMU_WAKE_DELAY_MS = 100;

// ADC1 (LDR + potentiometru)
static constexpr adc_bitwidth_t ADC_BITWIDTH = ADC_BITWIDTH_12;
static constexpr adc_atten_t ADC_ATTEN = ADC_ATTEN_DB_12;

inline void configureOutputMask(uint64_t pinMask)
{
    gpio_config_t ioConf = {};
    ioConf.pin_bit_mask = pinMask;
    ioConf.mode = GPIO_MODE_OUTPUT;
    ioConf.pull_up_en = GPIO_PULLUP_DISABLE;
    ioConf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    ioConf.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&ioConf));
}

inline void configureAdc1Channel(adc_channel_t channel)
{
    ensureAdc1Initialized();
    adc_oneshot_chan_cfg_t channelConfig = {};
    channelConfig.bitwidth = ADC_BITWIDTH;
    channelConfig.atten = ADC_ATTEN;
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1Handle, channel, &channelConfig));
}

inline void configLcd()
{
    uint64_t pinMask = (1ULL << LCD_RS) | (1ULL << LCD_E);
    for (int i = 0; i < LCD_DATA_PINS_COUNT; i++)
    {
        pinMask |= (1ULL << LCD_DATA[i]);
    }
    configureOutputMask(pinMask);

    vTaskDelay(pdMS_TO_TICKS(LCD_POWER_ON_DELAY_MS));
    gpio_set_level(LCD_RS, 0);
    gpio_set_level(LCD_E, 0);

    // Secventa standard HD44780 pentru trecerea in 4-bit
    lcdWriteNibble(LCD_INIT_8BIT_SEQ);
    vTaskDelay(pdMS_TO_TICKS(LCD_RESET_STEP_MS));
    lcdWriteNibble(LCD_INIT_8BIT_SEQ);
    esp_rom_delay_us(LCD_NIBBLE_DELAY_US);
    lcdWriteNibble(LCD_INIT_8BIT_SEQ);
    esp_rom_delay_us(LCD_NIBBLE_DELAY_US);
    lcdWriteNibble(LCD_INIT_4BIT_SEQ);
    esp_rom_delay_us(LCD_NIBBLE_DELAY_US);

    lcdCommand(LCD_CMD_FUNCTION_4BIT);
    lcdCommand(LCD_CMD_DISPLAY_ON);
    lcdCommand(LCD_CMD_ENTRY_MODE);
    lcdCommand(LCD_CMD_CLEAR);
    vTaskDelay(pdMS_TO_TICKS(LCD_CLEAR_DELAY_MS));
}

inline void configUltrasonicSensor()
{
    configureOutputMask(1ULL << TRIG_PIN);

    gpio_config_t echoConfig = {};
    echoConfig.pin_bit_mask = 1ULL << ECHO_PIN;
    echoConfig.mode = GPIO_MODE_INPUT;
    ESP_ERROR_CHECK(gpio_config(&echoConfig));

    gpio_set_level(TRIG_PIN, 0);
    ESP_LOGI(TAG, "Senzor Ultrasonic configurat.");
}

inline void configImu()
{
    i2c_master_bus_config_t busConfig = {};
    busConfig.i2c_port = IMU_I2C_PORT;
    busConfig.sda_io_num = SDA_PIN;
    busConfig.scl_io_num = SCL_PIN;
    busConfig.clk_source = I2C_CLK_SRC_DEFAULT;
    busConfig.glitch_ignore_cnt = IMU_GLITCH_IGNORE_CNT;
    busConfig.flags.enable_internal_pullup = IMU_INTERNAL_PULLUP;
    ESP_ERROR_CHECK(i2c_new_master_bus(&busConfig, &i2cBus));

    i2c_device_config_t deviceConfig = {};
    deviceConfig.dev_addr_length = IMU_ADDR_LEN;
    deviceConfig.device_address = MPU_ADDR;
    deviceConfig.scl_speed_hz = IMU_SCL_SPEED_HZ;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2cBus, &deviceConfig, &mpu));

    uint8_t whoAmI = 0;
    ESP_ERROR_CHECK(readRegisters(WHO_AM_I, &whoAmI, 1));
    if (whoAmI != IMU_EXPECTED_WHO_AM_I)
    {
        ESP_LOGE(TAG, "MPU6050 WHO_AM_I invalid: 0x%02X", whoAmI);
        ESP_ERROR_CHECK(ESP_ERR_INVALID_RESPONSE);
    }

    ESP_ERROR_CHECK(writeRegister(PWR_MGMT_1, IMU_WAKE_VAL));
    vTaskDelay(pdMS_TO_TICKS(IMU_WAKE_DELAY_MS));
    ESP_ERROR_CHECK(writeRegister(ACCEL_CONFIG, IMU_ACCEL_2G));
    ESP_ERROR_CHECK(writeRegister(GYRO_CONFIG, IMU_GYRO_250DPS));
    ESP_LOGI(TAG, "IMU MPU6050 configurat.");
}

inline void configPhotosensor()
{
    configureAdc1Channel(LDR_CHANNEL);
    ESP_LOGI(TAG, "Photosensor (LDR) configurat.");
}

inline void configPot()
{
    configureAdc1Channel(POT_CHANNEL);
    ESP_LOGI(TAG, "Potentiometru configurat.");
}

inline void configBuzzer()
{
    buzzerInit();
    ESP_LOGI(TAG, "Buzzer configurat pe GPIO %d.", BUZZER_PIN);
}

inline void configButton()
{
    initResetButton();
    initResetGameButton();
    ESP_LOGI(TAG, "Buton reset best score pe GPIO %d (pull-up intern).", RESET_BTN_PIN);
    ESP_LOGI(TAG, "Buton reset game pe GPIO %d (pull-up intern).", RESET_GAME_BTN_PIN);
}