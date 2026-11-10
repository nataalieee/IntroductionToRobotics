
#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>


enum MelodyType
{
    STARTING,
    STOPPING,
    WINNING,
    LOSING,
    PERFHIT
};

static uint8_t buzzerPin = 14;

void initBuzzer(uint8_t pin = buzzerPin);
void startMelody(MelodyType type, unsigned long now);
void updateMelody(unsigned long now);
void stopMelody();

#endif 
