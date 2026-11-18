#pragma once

#include "driver/gpio.h"
#include "driver/ledc.h"

// LEDC configuration
constexpr ledc_mode_t SPEED_MODE = LEDC_LOW_SPEED_MODE;
constexpr ledc_timer_t PWM_TIMER = LEDC_TIMER_0;
constexpr ledc_channel_t RED_CHANNEL = LEDC_CHANNEL_0;
constexpr ledc_channel_t GREEN_CHANNEL = LEDC_CHANNEL_1;
constexpr ledc_channel_t BLUE_CHANNEL = LEDC_CHANNEL_2;
constexpr uint32_t RGB_MAX_DUTY = (1U << 8) - 1;

// buzzer configuration
constexpr ledc_channel_t BUZZER_CHANNEL = LEDC_CHANNEL_3;
constexpr ledc_timer_t BUZZER_TIMER = LEDC_TIMER_1;
constexpr uint32_t BUZZER_MAX_DUTY = (1U << 10) - 1;

void configButtons()
{
    gpio_config_t button_config = {};
    button_config.pin_bit_mask = (1ULL << btnFloor1Pin) | (1ULL << btnFloor2Pin) | (1ULL << btnFloor3Pin);
    button_config.mode = GPIO_MODE_INPUT;
    button_config.pull_up_en = GPIO_PULLUP_ENABLE;
    button_config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    button_config.intr_type = GPIO_INTR_NEGEDGE;
    ESP_ERROR_CHECK(gpio_config(&button_config));
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_LOGI(TAG, "Buttons initialized");
}

void configRGBChannel(ledc_channel_t channel, gpio_num_t gpio){
    ledc_channel_config_t config = {};
    config.gpio_num = gpio;
    config.speed_mode = SPEED_MODE;
    config.channel = channel;
    config.timer_sel = PWM_TIMER;
    config.duty = 0;
    config.hpoint = 0;
    config.flags.output_invert = RGB_COMMON_ANODE ? 1 : 0;
    ESP_ERROR_CHECK(ledc_channel_config(&config));
}

void configRGBtimer(){
    ledc_timer_config_t timer_conf = {};
    timer_conf.speed_mode = SPEED_MODE;
    timer_conf.timer_num = PWM_TIMER;
    timer_conf.duty_resolution = LEDC_TIMER_8_BIT;
    timer_conf.freq_hz = 5000;
    timer_conf.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timer_conf));

    configRGBChannel(RED_CHANNEL, redPin);
    configRGBChannel(GREEN_CHANNEL, greenPin);
    configRGBChannel(BLUE_CHANNEL, bluePin);
}

void setRGBColor(uint8_t r, uint8_t g, uint8_t b){
    ESP_ERROR_CHECK(ledc_set_duty(SPEED_MODE, RED_CHANNEL, r));
    ESP_ERROR_CHECK(ledc_update_duty(SPEED_MODE, RED_CHANNEL));

    ESP_ERROR_CHECK(ledc_set_duty(SPEED_MODE, GREEN_CHANNEL, g));
    ESP_ERROR_CHECK(ledc_update_duty(SPEED_MODE, GREEN_CHANNEL));

    ESP_ERROR_CHECK(ledc_set_duty(SPEED_MODE, BLUE_CHANNEL, b));
    ESP_ERROR_CHECK(ledc_update_duty(SPEED_MODE, BLUE_CHANNEL));
}

void configLed(){
    gpio_config_t led_config = {};
    led_config.pin_bit_mask = (1ULL << ledFloor1Pin) | (1ULL << ledFloor2Pin) | (1ULL << ledFloor3Pin) | (1ULL << stateElevatorPin);
    led_config.mode = GPIO_MODE_OUTPUT;
    led_config.pull_up_en = GPIO_PULLUP_DISABLE;
    led_config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    led_config.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&led_config));
  
    gpio_set_level(ledFloor1Pin, 0);
    gpio_set_level(ledFloor2Pin, 0);
    gpio_set_level(ledFloor3Pin, 0);
    gpio_set_level(stateElevatorPin, 0);
}

void configBuzzer(){
    ledc_timer_config_t buzzer_timer = {};
    buzzer_timer.speed_mode = SPEED_MODE;
    buzzer_timer.timer_num = BUZZER_TIMER;
    buzzer_timer.duty_resolution = LEDC_TIMER_10_BIT; 
    buzzer_timer.freq_hz = 2000;                         
    buzzer_timer.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&buzzer_timer));

    ledc_channel_config_t buzzer_channel = {};
    buzzer_channel.gpio_num = buzzerPin;
    buzzer_channel.speed_mode = SPEED_MODE;
    buzzer_channel.channel = BUZZER_CHANNEL;
    buzzer_channel.timer_sel = BUZZER_TIMER;
    buzzer_channel.duty = 0; 
    buzzer_channel.hpoint = 0;
    ESP_ERROR_CHECK(ledc_channel_config(&buzzer_channel));
}

void configDisplay(){
    gpio_config_t disp_config = {};
    disp_config.pin_bit_mask = (1ULL << dataPin) | (1ULL << clockPin) | (1ULL << latchPin) | (1ULL << displayPin);
    disp_config.mode = GPIO_MODE_OUTPUT;
    disp_config.pull_up_en = GPIO_PULLUP_DISABLE;
    disp_config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    disp_config.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&disp_config));

    gpio_set_level(dataPin, 0);
    gpio_set_level(clockPin, 0);
    gpio_set_level(latchPin, 0);

    gpio_set_level(displayPin, 0);
}
