
#include "buzzer.h"

struct Note
{
    uint16_t frequency;
    uint16_t duration;
};


static const Note startingMelody[] =
{
    {523, 180},
    {659, 180},
    {784, 250},
    {1047, 450},
    {0, 150},
    {1047, 350}
};

static const Note stoppingMelody[] =
{
    {784, 100},
    {523, 180}
};

const Note perfectHitMelody[] = {
    {1568, 80},
    {0, 30},
    {2093, 80},
    {0, 30},
    {2637, 120},
    {3136, 180},
    {0, 50},
    {2093, 100},
    {2637, 100},
    {3136, 100},
    {3520, 450}
};

static const Note winningMelody[] =
{
    {523, 180},
    {659, 180},
    {784, 180},
    {1047, 350},
    {784, 150},
    {1047, 150},
    {1175, 350},
    {1047, 180},
    {1175, 180},
    {1319, 650}
};

static const Note losingMelody[] =
{
    {784, 300},
    {698, 300},
    {659, 400},
    {587, 400},
    {523, 700},
    {392, 900}
};

static const Note* currentMelody = nullptr;
static uint8_t melodyLength = 0;
static uint8_t currentNote = 0;

static unsigned long previousNoteTime = 0;
static bool isPlaying = false;

void initBuzzer(uint8_t pin)
{
    buzzerPin = pin;

    pinMode(buzzerPin, OUTPUT);
    noTone(buzzerPin);
}

void stopMelody()
{
    noTone(buzzerPin);

    isPlaying = false;
    currentMelody = nullptr;
    melodyLength = 0;
    currentNote = 0;
}

void startMelody(MelodyType type, unsigned long now)
{
    stopMelody();

    switch (type)
    {
        case STARTING:
            currentMelody = startingMelody;
            melodyLength = sizeof(startingMelody) / sizeof(startingMelody[0]);
            break;

        case STOPPING:
            currentMelody = stoppingMelody;
            melodyLength = sizeof(stoppingMelody) / sizeof(stoppingMelody[0]);
            break;

        case WINNING:
            currentMelody = winningMelody;
            melodyLength = sizeof(winningMelody) / sizeof(winningMelody[0]);
            break;

        case LOSING:
            currentMelody = losingMelody;
            melodyLength = sizeof(losingMelody) / sizeof(losingMelody[0]);
            break;
        case PERFHIT:
            currentMelody=perfectHitMelody;
            melodyLength=sizeof(perfectHitMelody)/sizeof(perfectHitMelody[0]);
            break;
    }

    currentNote = 0;
    previousNoteTime = now;
    isPlaying = true;

    if (currentMelody[currentNote].frequency > 0)
    {
        tone(buzzerPin, currentMelody[currentNote].frequency);
    }
    else
    {
        noTone(buzzerPin);
    }
}


void updateMelody(unsigned long now)
{
    if (!isPlaying) return;

    if (now - previousNoteTime >= currentMelody[currentNote].duration)
    {
        currentNote++;

        if (currentNote >= melodyLength)
        {
            stopMelody();
            return;
        }

        previousNoteTime = now;

        if (currentMelody[currentNote].frequency > 0)
        {
            tone(buzzerPin, currentMelody[currentNote].frequency);
        }
        else
        {
            noTone(buzzerPin);
        }
    }
}
