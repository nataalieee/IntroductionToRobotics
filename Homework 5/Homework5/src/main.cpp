#include <Arduino.h>
#include <Preferences.h>
#include "buzzer.h"

// pentru best record
Preferences preferences;
uint32_t error_min = 5001;
const uint8_t buttonPin = 19;
bool buttonEvent=false;
bool score_reseted=false;
unsigned int debounceDelay=30;
unsigned int lastDebounceTime=0;
unsigned int last_score_updated_time=0;

// joystick
const uint8_t joystickXPin = 34;
const uint8_t joystickYPin = 35;
const uint8_t joystickBPin = 32;

const unsigned long joystick_delay = 30;
unsigned long prev_joystick = 0;
unsigned long prev_joystick_pot = 0;

const int joystick_center = 2048;
const int js_dead_zone = 1500;

volatile bool joystickEvent = false;
bool joystick_pressed = false;

// shift register connections
const uint8_t dataPin = 23;  // DS
const uint8_t clockPin = 18; // SHCP
const uint8_t latchPin = 22; // STCP

// Four-digit display connections
const uint8_t displayDigits[4] = {25, 26, 27, 33};
const uint8_t displayCount = 4;
const bool COMMON_ANODE = false;

// Display control logic
const uint8_t DIGIT_ON = COMMON_ANODE ? HIGH : LOW;
const uint8_t DIGIT_OFF = COMMON_ANODE ? LOW : HIGH;

const uint8_t byteEncodings[11] = {
    0b11111100, // 0
    0b01100000, // 1
    0b11011010, // 2
    0b11110010, // 3
    0b01100110, // 4
    0b10110110, // 5
    0b10111110, // 6
    0b11100000, // 7
    0b11111110, // 8
    0b11110110, // 9
    0b00000000  // nimic
};

const uint8_t nimic = 0b00000000;

// Initial display buffer
uint8_t displayBuffer[4] = {
    byteEncodings[1],
    byteEncodings[2],
    byteEncodings[3],
    byteEncodings[4]};

// display multiplexing
const uint32_t REFRESH_INTERVAL_MS = 1;
const unsigned long between_digits_delay = 1;

uint32_t lastRefreshMs = 0;
unsigned long prev_digits_time = 0;

uint8_t currentDigit = 0;

// Game numbers
int target_number;
int to_show_number = 5000;
int stopped_number;
unsigned long stopped_sec;

// game state
bool started = false;
bool game_stopped = false;
bool timer_running = false;
bool reseted = false;

// result display
const unsigned long RESULT_DELAY = 1000;
const unsigned long BLINK_INTERVAL = 500;

unsigned long resultStartTime = 0;
unsigned long lastBlinkTime = 0;

bool showResult = false;
bool resultVisible = false;

// buzzer and songs
bool to_sing = false;
bool result_melody_played = false;

int delay_between_songs = 500;

// Interrupt Service Routine
void IRAM_ATTR handleButtonInterrupt()
{
  buttonEvent = true;
}

void IRAM_ATTR joystickISR()
{
  joystickEvent = true;
}

void deactivateAllDigits()
{
  for (uint8_t i = 0; i < displayCount; i++)
  {
    digitalWrite(displayDigits[i], DIGIT_OFF);
  }
}
// Activează doar cifra curentă
void activateDisplay(uint8_t displayNumber)
{
  deactivateAllDigits();
  if (displayNumber < displayCount)
  {
    digitalWrite(displayDigits[displayNumber], DIGIT_ON);
  }
}

// Manually transmit an 8-bit segment pattern
void writeReg(uint8_t logicalPattern)
{
  // Convert logical segments to electrical levels
  uint8_t pattern = COMMON_ANODE
                        ? static_cast<uint8_t>(~logicalPattern)
                        : logicalPattern;
  digitalWrite(latchPin, LOW);
  // Transmit 8 bits, MSB first
  for (int i = 7; i >= 0; i--)
  {
    // Extract the current bit
    uint8_t bit = (pattern >> i) & 0x01;
    // Generate the clock signal manually
    digitalWrite(clockPin, LOW);
    digitalWrite(dataPin, bit);
    digitalWrite(clockPin, HIGH);
    digitalWrite(clockPin, LOW);
  }
  // Update the parallel outputs
  digitalWrite(latchPin, HIGH);
}

void refreshDisplay()
{
  uint32_t now = millis();
  // Is it time to refresh the next digit?
  if (now - lastRefreshMs < REFRESH_INTERVAL_MS)
  {
    return;
  }
  lastRefreshMs = now;
  // Prevent ghosting
  deactivateAllDigits();
  // Update the segments for the current digit
  writeReg(displayBuffer[currentDigit]);
  // Enable the selected digit
  activateDisplay(currentDigit);
  // Move to the next digit
  currentDigit = (currentDigit + 1) % displayCount;
}

void setDisplayNumber(uint16_t number)
{
  if (number == 0)
  {
    displayBuffer[0] = displayBuffer[1] = displayBuffer[2] = nimic;
    displayBuffer[3] = byteEncodings[0];
    return;
  }
  uint8_t nr_cifre = log10(number) + 1;

  //  Keep only the last four decimal digits
  number %= 10000;

  // Fill the display from right to left
  for (int i = displayCount - 1; i >= 0; i--)
  {
    uint8_t digit = number % 10;
    displayBuffer[i] = byteEncodings[digit];
    number /= 10;
  }
  // completely turn off the first digits if they are 0 (eg: 0029) 
  if (nr_cifre < displayCount)
  {
    for (int i = 0; i < displayCount - nr_cifre; i++)
      displayBuffer[i] = nimic;
  }
}

void reset()
{
  // stop current melody
  stopMelody();

  // game states
  started = false;
  game_stopped = false;
  timer_running = false;
  reseted = false;

  // joystick and buzzer states
  joystick_pressed = false;
  to_sing = false;
  result_melody_played = false;

  // result display
  showResult = false;
  resultVisible = false;

  // game numbers
  to_show_number = 5000;

  // generate first target number
  target_number = random(0, 4500);
  target_number = (target_number / 5) * 5;
}

void updateJoystick(unsigned long currentTime)
{
  if (joystickEvent)
  {
    joystickEvent = false;
    if (currentTime - prev_joystick >= joystick_delay)
    {
      // Verificam daca butonul este efectiv apasat
      if (digitalRead(joystickBPin) == LOW && !game_stopped && !joystick_pressed)
      {
        prev_joystick = currentTime;
        joystick_pressed = true;
        timer_running = false;
        to_sing = true;
        if (to_show_number == 0)
          stopped_number = 0;
        else
          stopped_number = to_show_number + 1;
        stopped_sec = currentTime;
        game_stopped = true;
        startMelody(STOPPING, currentTime);
        // STOP THE GAME
      }
    }
  }
  if (currentTime - prev_joystick_pot >= joystick_delay)
  {
    int yValue = analogRead(joystickYPin);
    // sus
    if (yValue < joystick_center - js_dead_zone)
    {
      started = true;
      timer_running = true;
    }
    // jos
    else if (yValue > joystick_center + js_dead_zone)
    {
      reset();
    }
    prev_joystick_pot = currentTime;
  }
}

void madeSetup(unsigned long now)
{
  refreshDisplay();
  if (!started)
  {
    setDisplayNumber(target_number);
  }
}

void updateTimer(unsigned long now)
{
  if (!timer_running || game_stopped) return;
   
  if (now - prev_digits_time >= between_digits_delay)
  {
    setDisplayNumber(to_show_number);
    if (to_show_number >= 1)
      to_show_number--;
    prev_digits_time = now;
  }
}

void print_msj(char *msj, int diff)
{
  Serial.print(msj);
  Serial.print("(difference ");
  Serial.print(diff);
  Serial.println(")");
}

void updateScoreAndMusic(unsigned long now)
{
  if (joystick_pressed && to_sing && now - stopped_sec >= delay_between_songs && !result_melody_played)
  {
    int diff = abs(target_number - stopped_number);
    if (diff < error_min)
    {
      Serial.println("NEW RECORD !!!");
      error_min = diff;
      preferences.putUInt("best", error_min);
    }
    if (diff <= 150)
    {
      print_msj("IT'S A PERFECT HIT ", diff);
      startMelody(PERFHIT, now);
    }
    else if (diff <= 1000)
    {
      print_msj("SUPER! YOU WON ", diff);
      startMelody(WINNING, now);
    }
    else
    {
      print_msj("OH, YOU LOST ", diff);
      startMelody(LOSING, now);
    }

    Serial.print("Target number: ");
    Serial.println(target_number);
    Serial.print("Current pressed number: ");
    Serial.println(stopped_number);
    Serial.println();
    result_melody_played = true;
    to_sing = false;
  }
}

void updateResultDisplay(unsigned long now)
{
  if (!game_stopped || !result_melody_played)
    return;

  // waiting 500 ms after the game stopped
  if (!showResult)
  {
    if (now - stopped_sec >= 500)
    {
      showResult = true;
      resultVisible = true;
      lastBlinkTime = now;
    }
    else return;
  }

  // changing the blincking state
  if (now - lastBlinkTime >= 500)
  {
    lastBlinkTime = now;
    resultVisible = !resultVisible;
  }

  if (resultVisible)
  {
    setDisplayNumber(abs(target_number - stopped_number));
  }
  else
  {
    deactivateAllDigits();
  }
}

void updateButton(unsigned long currentTime)
{
  if (buttonEvent)
  {
    buttonEvent = false; 
  
    if (currentTime - lastDebounceTime > debounceDelay && digitalRead(buttonPin)== LOW)
    {
      error_min=5001;
      score_reseted=true;
      lastDebounceTime = currentTime;
    }
  }

  if(currentTime - last_score_updated_time > debounceDelay){
    if(score_reseted){
      score_reseted=false;
      preferences.putUInt("best", error_min);
      Serial.print("The global record was reseted. Minimal error: 5000");
      Serial.println();
    }
    last_score_updated_time=currentTime;
  }
}

void setup()
{
    Serial.begin(115200);
    analogReadResolution(12);
    initBuzzer();
    // shift register
    pinMode(dataPin, OUTPUT);
    pinMode(clockPin, OUTPUT);
    pinMode(latchPin, OUTPUT);

    digitalWrite(dataPin, LOW);
    digitalWrite(clockPin, LOW);
    digitalWrite(latchPin, LOW);

    // Initially disable all four digits
    for (uint8_t i = 0; i < displayCount; i++)
    {
        pinMode(displayDigits[i], OUTPUT);
        digitalWrite(displayDigits[i], DIGIT_OFF);
    }

    // Initially turn off all segments
    writeReg(0b00000000);

    // joystick
    pinMode(joystickBPin, INPUT_PULLUP);

    attachInterrupt(
        digitalPinToInterrupt(joystickBPin),
        joystickISR,
        FALLING
    );

    // generate first target number
    target_number = random(0, 4500);
    target_number = (target_number / 5) * 5;

    //record
    preferences.begin("record", false);
    pinMode(buttonPin, INPUT_PULLUP);
    attachInterrupt(
        digitalPinToInterrupt(buttonPin),
        handleButtonInterrupt,
        FALLING
    );
    // UNCOMMENT TO RESET RECORD
    // preferences.putUInt("best", 5001);

    error_min = preferences.getUInt("best", 5001);

    if (error_min == 5001)
    {
        Serial.println("No record yet!");
        Serial.println();
    }
    else
    {
        Serial.print("Current record: ");
        Serial.println(error_min);
        Serial.println();
    }
    //start the song
    startMelody(STARTING, 0);
}


void loop()
{
  unsigned long currentTime = millis();
  refreshDisplay();
  madeSetup(currentTime);
  updateTimer(currentTime);
  updateJoystick(currentTime);

  updateMelody(currentTime);
  updateScoreAndMusic(currentTime);
  updateResultDisplay(currentTime);
  updateButton(currentTime);
}
