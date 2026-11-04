#include <Arduino.h>

// pins
const int buttonPin = 21;
const int ledPin = 18;
const int hbPin = 2;

// debouncing values
volatile bool buttonEvent = false;
const unsigned long debounceDelay = 30;
unsigned long lastDebounceTime = 0;

// long press
unsigned long start_press_time = 0;
unsigned long longpress_delay = 1000;
bool e_apasare = true;
bool was_long_pressed = false;

// heart beat
unsigned long hb_delay = 500;
unsigned long prev_hb = 0;
bool hb_led_state = LOW;

// blinking external led
unsigned long prev_time_led = 0;
unsigned long led_delay = 500;
int led_power = 0;

// lamp states
int cnt_state = 0;

enum LampMode
{
  MODE_OFF,
  MODE_DIM,
  MODE_FULL,
  MODE_BLINK
};

String state_name[4] = {"OFF", "DIM", "FULL", "BLINK"};

// Interrupt Service Routine
void IRAM_ATTR handleButtonInterrupt()
{
  buttonEvent = true;
}
void setup()
{
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  pinMode(hbPin, OUTPUT);
  Serial.begin(115200);

  attachInterrupt(digitalPinToInterrupt(buttonPin),handleButtonInterrupt,FALLING);
}
void aprinde(int state, unsigned long current_time)
{
  if (state == 0)
  {
    analogWrite(ledPin, 0);
  }
  else if (state == 1)
  {
    analogWrite(ledPin, 64);
  }
  else if (state == 2)
  {
    analogWrite(ledPin, 255);
  }
  else
  {
    led_power = 0;
    analogWrite(ledPin, led_power);
    prev_time_led = current_time;
  }
}
void updateHeartbeat(unsigned long now)
{
  if (now - prev_hb >= hb_delay)
  {
    hb_led_state = !hb_led_state;
    digitalWrite(hbPin, hb_led_state);
    prev_hb = now;
  }
}
void updateLamp(unsigned long now)
{
  if (now - prev_time_led >= led_delay && cnt_state == 3)
  {
    led_power = 255 - led_power;
    analogWrite(ledPin, led_power);
    prev_time_led = now;
  }
}
void updateButton(unsigned long currentTime)
{
  if (buttonEvent)
  {
    buttonEvent = false; 

    if (currentTime - lastDebounceTime > debounceDelay)
    {
      if (e_apasare)
      {
        start_press_time = currentTime;
        was_long_pressed = false;
        e_apasare=false;
        
        attachInterrupt(digitalPinToInterrupt(buttonPin), handleButtonInterrupt, RISING);
      }
      else
      {
        if (!was_long_pressed)
        {
          
          cnt_state = (cnt_state + 1) % 4;
          aprinde(cnt_state, currentTime);
          Serial.print("Stare noua: ");
          Serial.println(state_name[cnt_state]);
        }
        e_apasare = true;

        attachInterrupt(digitalPinToInterrupt(buttonPin), handleButtonInterrupt, FALLING);
      }

      lastDebounceTime = currentTime;
    }
  }
  if (!e_apasare && !was_long_pressed)
  {
    if (currentTime - start_press_time >= longpress_delay)
    {
      was_long_pressed = true; 
      Serial.println("Long press detectat! Trecere in OFF.");
      cnt_state = MODE_OFF;
      aprinde(cnt_state, currentTime);
    }
  }
}
void loop()
{
  unsigned long currentTime = millis();
  updateButton(currentTime);
  updateHeartbeat(currentTime);
  updateLamp(currentTime);
}
