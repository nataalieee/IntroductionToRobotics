#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <atomic>
#include "esp_timer.h"

using namespace std;
static const char *TAG = "ELEVATOR";

// Shift Register
constexpr gpio_num_t dataPin = GPIO_NUM_23;
constexpr gpio_num_t clockPin = GPIO_NUM_18;
constexpr gpio_num_t latchPin = GPIO_NUM_22;

// 7-Segment Digit Control (Common Cathode -> LOW = ON)
constexpr gpio_num_t displayPin = GPIO_NUM_25;

// Buzzer
constexpr gpio_num_t buzzerPin = GPIO_NUM_14;

// Butoane 
constexpr gpio_num_t btnFloor1Pin = GPIO_NUM_19;
constexpr gpio_num_t btnFloor2Pin = GPIO_NUM_16;
constexpr gpio_num_t btnFloor3Pin = GPIO_NUM_17;

// RGB LED
constexpr gpio_num_t redPin = GPIO_NUM_4;
constexpr gpio_num_t greenPin = GPIO_NUM_13;
constexpr gpio_num_t bluePin = GPIO_NUM_21;

// LED-uri 
constexpr gpio_num_t ledFloor1Pin = GPIO_NUM_32;
constexpr gpio_num_t ledFloor2Pin = GPIO_NUM_2;
constexpr gpio_num_t ledFloor3Pin = GPIO_NUM_5;
constexpr gpio_num_t stateElevatorPin = GPIO_NUM_26;

constexpr uint8_t byteEncodings[3] = {
    0b01100000, // 1
    0b11011010, // 2
    0b11110010  // 3
};
constexpr bool COMMON_ANODE = false;
constexpr bool RGB_COMMON_ANODE = false;

enum elevatorState
{
    MOVING_UP,
    MOVING_DOWN,
    STOPPED,
    DOORS_OPEN,
    DOORS_CLOSE
};

elevatorState currentState = STOPPED;

uint8_t floorsRequested = 0b00;
uint8_t currentFloor = 0;
uint8_t floor1 = 0b0001;
uint8_t floor2 = 0b0010;
uint8_t floor3 = 0b0100;
static int64_t lastPressTime[3] = {0, 0, 0};
gpio_num_t buttonsFloorPins[3] = {btnFloor1Pin, btnFloor2Pin, btnFloor3Pin};
gpio_num_t ledFloorPins[3] = {ledFloor1Pin, ledFloor2Pin, ledFloor3Pin};
constexpr int64_t buttonsDebounce = 150;

#include "config.h"

void setDisplayNumber(int floor)
{
    // Convert logical segments to electrical levels
    uint8_t pattern = COMMON_ANODE
                          ? static_cast<uint8_t>(~byteEncodings[floor])
                          : byteEncodings[floor];

    gpio_set_level(latchPin, 0);

    // Transmit 8 bits, MSB first
    for (int i = 7; i >= 0; i--)
    {
        // Extract the current bit
        uint8_t bit = (pattern >> i) & 0x01;
        // Generate the clock signal manually
        gpio_set_level(clockPin, 0);
        gpio_set_level(dataPin, bit);
        gpio_set_level(clockPin, 1);
        //gpio_set_level(clockPin, 0);
    }
    // Update the parallel outputs
    gpio_set_level(latchPin, 1);
}

void openAndCloseDoors(){
    currentState = DOORS_OPEN;
    vTaskDelay(pdMS_TO_TICKS(500));
    currentState = STOPPED;
    floorsRequested &= ~(1U << currentFloor);
    vTaskDelay(pdMS_TO_TICKS(750));
    currentState = DOORS_CLOSE;
    ESP_LOGI(TAG, "State: DOORS CLOSING\n");
    vTaskDelay(pdMS_TO_TICKS(500));
}

void getBtnsInput()
{
    int64_t now = esp_timer_get_time() / 1000;
    int etaj[3] = {0};

    if (gpio_get_level(btnFloor1Pin) == 0)
    {
        etaj[0] = 1;
    }
    if (gpio_get_level(btnFloor2Pin) == 0)
    {
        etaj[1] = 1;
    }
    if (gpio_get_level(btnFloor3Pin) == 0)
    {
        etaj[2] = 1;
    }
    for (int e = 0; e < 3; e++)
    {
        if (etaj[e])
        {
            if (now - lastPressTime[e] < buttonsDebounce)
                {   
                    continue;
                }
            lastPressTime[e] = now;
            ESP_LOGI(TAG,"Floor %d requested",e+1);
            floorsRequested |= (1 << e);
        }
    }
}

void elevator_moving_up(){
    ESP_LOGI(TAG, "State: MOVING UP: %d -> %d",currentFloor+1, currentFloor + 2);
    currentState = MOVING_UP;
    
    vTaskDelay(pdMS_TO_TICKS(1500));
    currentFloor++;
    setDisplayNumber(currentFloor);
    ESP_LOGI(TAG,"Reached floor %d", currentFloor+1);
    if(floorsRequested & (1U << currentFloor)) openAndCloseDoors();
    
}

void elevator_moving_down(){
    ESP_LOGI(TAG, "State: MOVING DOWN: %d -> %d",currentFloor+1, currentFloor);
    currentState = MOVING_DOWN;
    vTaskDelay(pdMS_TO_TICKS(1500));
    currentFloor--;
    setDisplayNumber(currentFloor);
    ESP_LOGI(TAG, "Reached floor %d", currentFloor+1);
    if(floorsRequested & (1U << currentFloor)) openAndCloseDoors();
}

void elevator_stopped(){
    currentState = STOPPED;
}

void updateElevatorLogic(){
    if (floorsRequested & (1U << currentFloor)) {
        openAndCloseDoors();
        return;
    }
    
    if ((floorsRequested >> (currentFloor + 1)) > 0){
        elevator_moving_up();
    }
    else
    {
        uint8_t etjae_ramase_jos = floorsRequested & 0b11;
        if (etjae_ramase_jos > 0)
            {
                elevator_moving_down();
            }
        else
            {
                elevator_stopped();
            }
    }
}

void updateLeds(){
    for (int etaj = 0; etaj <= 2; etaj++)
    {
        uint8_t mask=1U<<etaj;
        if ((floorsRequested & mask)!=0)
            gpio_set_level(ledFloorPins[etaj], 1);
        else
            gpio_set_level(ledFloorPins[etaj], 0);
    }

    switch(currentState){
        case MOVING_DOWN:
            gpio_set_level(stateElevatorPin,1);
            vTaskDelay(pdMS_TO_TICKS(200));
            gpio_set_level(stateElevatorPin,0);
            vTaskDelay(pdMS_TO_TICKS(200));
            return;
        case MOVING_UP:
            gpio_set_level(stateElevatorPin,1);
            vTaskDelay(pdMS_TO_TICKS(200));
            gpio_set_level(stateElevatorPin,0);
            vTaskDelay(pdMS_TO_TICKS(200));
            return;
        default:
            gpio_set_level(stateElevatorPin,0);
            return;

    }
}

void updateRGB(){
    switch (currentState){
    case DOORS_OPEN:
        setRGBColor(0, RGB_MAX_DUTY, 0);
        vTaskDelay(pdMS_TO_TICKS(200));
        setRGBColor(0, 0, 0);
        vTaskDelay(pdMS_TO_TICKS(200));
        return;

    case DOORS_CLOSE:
        setRGBColor(RGB_MAX_DUTY, 0, 0);
        vTaskDelay(pdMS_TO_TICKS(200));
        setRGBColor(0, 0, 0);
        vTaskDelay(pdMS_TO_TICKS(200));
        return;

    case MOVING_UP:
        setRGBColor(0, 0, RGB_MAX_DUTY);
        return;

    case MOVING_DOWN:
        setRGBColor(RGB_MAX_DUTY, RGB_MAX_DUTY / 2, 0);
        return;

    case STOPPED:
        setRGBColor(0, 0, 0);
        return;
    }
}

void stopBuzzer() {
    ledc_set_duty(LEDC_LOW_SPEED_MODE, BUZZER_CHANNEL, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, BUZZER_CHANNEL);
}

void elevatorArrivingSounds() {
    for (int i = 0; i < 2; i++) {
        ledc_set_freq(SPEED_MODE, BUZZER_TIMER, 2000);
        ledc_set_duty(SPEED_MODE, BUZZER_CHANNEL, 150);
        ledc_update_duty(SPEED_MODE, BUZZER_CHANNEL);

        vTaskDelay(pdMS_TO_TICKS(120));
        stopBuzzer();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void elevatorMovingSounds() {
    ledc_set_freq(SPEED_MODE, BUZZER_TIMER, 1000);

    ledc_set_duty(SPEED_MODE, BUZZER_CHANNEL, 100);
    ledc_update_duty(SPEED_MODE, BUZZER_CHANNEL);
}

void updateBuzzer(){
    switch(currentState){
        case DOORS_OPEN:
            elevatorArrivingSounds();
            stopBuzzer();
            return;
        case STOPPED:
            stopBuzzer();
            return;
        case MOVING_DOWN:
            elevatorMovingSounds();
            return;
        case MOVING_UP:
            elevatorMovingSounds();
            return;
        case DOORS_CLOSE:
            elevatorArrivingSounds();
            stopBuzzer();
            return;
    }
}

void getInput (void* pvParameters) {
    while (true) {
        getBtnsInput();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void elevatorTask(void* pvParameters) {
    while (true) {
        updateElevatorLogic();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void ledsTask(void* pvParameters) {
    while (true) {
        updateLeds();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void rgbTask(void* pvParameters) {
    while (true) {
        updateRGB();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void buzzerTask(void* pvParameters) {
    while (true) {
        updateBuzzer();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

extern "C" void app_main(void)
{
    esp_log_level_set(TAG, ESP_LOG_DEBUG);

    configButtons();
    ESP_LOGI(TAG, "Buttons configured");

    configRGBtimer();
    ESP_LOGI(TAG, "RGB configured");

    configLed();
    ESP_LOGI(TAG, "LEDs configured");

    configBuzzer();
    ESP_LOGI(TAG, "Buzzer configured");

    configDisplay();
    setDisplayNumber(currentFloor);
    ESP_LOGI(TAG, "Display configured");

    ESP_LOGI(TAG, "Initialized at floor 1.");

    xTaskCreatePinnedToCore(getInput, "input", 2048, NULL, 3, NULL,0);
    xTaskCreatePinnedToCore(elevatorTask, "elevator logic", 2048, NULL, 3, NULL,1);
    xTaskCreatePinnedToCore(ledsTask, "leduri", 2048, NULL, 1, NULL,0);
    xTaskCreatePinnedToCore(rgbTask, "RGB led", 2048, NULL, 1, NULL,0);
    xTaskCreatePinnedToCore(buzzerTask, "Buzzer", 2048, NULL, 1, NULL,1);
}

