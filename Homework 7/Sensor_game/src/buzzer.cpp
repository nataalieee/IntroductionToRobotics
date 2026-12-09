#include "buzzer.h"
#include "display.h"
#include "eatinggame.h"
#include "gamelogic.h"
#include "hardware.h"
#include "driver/ledc.h"
#include "esp_err.h"
#include <cstddef>
#include <iterator>

// Config LEDC
static constexpr ledc_mode_t BUZZER_LEDC_MODE = LEDC_LOW_SPEED_MODE;
static constexpr ledc_timer_t BUZZER_LEDC_TIMER = LEDC_TIMER_0;
static constexpr ledc_channel_t BUZZER_LEDC_CHANNEL = LEDC_CHANNEL_0;
static constexpr ledc_timer_bit_t BUZZER_LEDC_RES = LEDC_TIMER_10_BIT;
static constexpr uint32_t BUZZER_INIT_FREQ_HZ = 1000;
static constexpr uint32_t BUZZER_INIT_DUTY = 0;

// Volume (duty 10-bit: 0..1023)
static constexpr uint32_t DUTY_NORMAL = 512;
static constexpr uint32_t DUTY_NIGHTMARE = 420;
static constexpr uint32_t DUTY_SUBTLE = 360;
static constexpr uint32_t DUTY_LOVE = 260;
static constexpr uint32_t DUTY_HAPPY = 230;
static constexpr uint32_t DUTY_SAD = 170;
static constexpr uint32_t DUTY_SLEEP = 130;

// Articulatie si avertizare timp
static constexpr int64_t LOW_TIME_THRESHOLD_MS = 3500;
static constexpr uint16_t LONG_NOTE_MS = 120;
static constexpr uint16_t LONG_NOTE_GAP_MS = 18;
static constexpr uint16_t MED_NOTE_MS = 50;
static constexpr uint16_t MED_NOTE_GAP_MS = 10;

// Comenzi pentru buzzerTask: -1 stop, 0 nimic, >0 BuzzerSound
static constexpr int CMD_STOP = -1;
static constexpr int CMD_NONE = 0;

// Frecvente note (Hz)
static constexpr uint16_t NOTE_REST = 0;
static constexpr uint16_t NOTE_A3 = 220;
static constexpr uint16_t NOTE_C4 = 262;
static constexpr uint16_t NOTE_DS4 = 311;
static constexpr uint16_t NOTE_GS4 = 415;
static constexpr uint16_t NOTE_A4 = 440;
static constexpr uint16_t NOTE_AS4 = 466;
static constexpr uint16_t NOTE_B4 = 494;
static constexpr uint16_t NOTE_C5 = 523;
static constexpr uint16_t NOTE_CS5 = 554;
static constexpr uint16_t NOTE_D5 = 587;
static constexpr uint16_t NOTE_DS5 = 622;
static constexpr uint16_t NOTE_E5 = 659;
static constexpr uint16_t NOTE_F5 = 698;
static constexpr uint16_t NOTE_FS5 = 740;
static constexpr uint16_t NOTE_G5 = 784;
static constexpr uint16_t NOTE_GS5 = 831;
static constexpr uint16_t NOTE_A5 = 880;
static constexpr uint16_t NOTE_B5 = 988;
static constexpr uint16_t NOTE_C6 = 1047;
static constexpr uint16_t NOTE_D6 = 1175;
static constexpr uint16_t NOTE_E6 = 1319;
static constexpr uint16_t NOTE_G6 = 1568;
static constexpr uint16_t NOTE_A6 = 1760;
static constexpr uint16_t NOTE_C7 = 2093;

struct Note
{
    uint16_t freq;
    uint16_t durationMs;
};

struct MelodyDef
{
    const Note *notes;
    size_t length;
    uint32_t duty;
    bool loop;
};

static const Note melodyStartup[] = {
    {NOTE_C5, 85}, {NOTE_E5, 85}, {NOTE_G5, 85}, {NOTE_C6, 220}
};

static const Note melodyTaskAlert[] = {
    {NOTE_G5, 80}, {NOTE_E5, 80}, {NOTE_A5, 140}
};

static const Note melodyNightmare[] = {
    {NOTE_E5, 160}, {NOTE_F5, 160}, {NOTE_E5, 160}, {NOTE_AS4, 280}, {NOTE_REST, 90},
    {NOTE_E5, 160}, {NOTE_G5, 160}, {NOTE_FS5, 160}, {NOTE_C5, 280}, {NOTE_REST, 110},
    {NOTE_B4, 130}, {NOTE_C5, 130}, {NOTE_D5, 130}, {NOTE_DS5, 240}, {NOTE_E5, 130},
    {NOTE_AS4, 300}, {NOTE_REST, 350}
};

static const Note melodyTimeLow[] = {
    {NOTE_E5, 55}, {NOTE_REST, 95}, {NOTE_E5, 55}, {NOTE_REST, 95},
    {NOTE_F5, 55}, {NOTE_REST, 95}, {NOTE_F5, 55}, {NOTE_REST, 95},
    {NOTE_FS5, 55}, {NOTE_REST, 80}, {NOTE_FS5, 55}, {NOTE_REST, 80},
    {NOTE_G5, 55}, {NOTE_REST, 65}, {NOTE_GS5, 55}, {NOTE_REST, 65}
};

static const Note melodySleep[] = {
    {NOTE_E5, 220}, {NOTE_E5, 220}, {NOTE_G5, 380}, {NOTE_REST, 60},
    {NOTE_E5, 200}, {NOTE_G5, 200}, {NOTE_C6, 320},
    {NOTE_B5, 220}, {NOTE_A5, 260}, {NOTE_G5, 420}
};

static const Note melodyLove[] = {
    {NOTE_E6, 100}, {NOTE_G6, 160}, {NOTE_E6, 90}, {NOTE_D6, 100}, {NOTE_E6, 220},
    {NOTE_REST, 70}, {NOTE_G6, 100}, {NOTE_A6, 180}, {NOTE_G6, 120}, {NOTE_E6, 280}
};

static const Note melodyHappy[] = {
    {NOTE_C6, 80}, {NOTE_E6, 100}, {NOTE_G6, 130}, {NOTE_E6, 80}, {NOTE_A6, 180},
    {NOTE_REST, 50}, {NOTE_G6, 90}, {NOTE_E6, 100}, {NOTE_C7, 180}, {NOTE_A6, 100},
    {NOTE_G6, 250}
};

static const Note melodySad[] = {
    {NOTE_A6, 180}, {NOTE_G6, 200}, {NOTE_E6, 250}, {NOTE_D6, 300},
    {NOTE_REST, 100}, {NOTE_E6, 150}, {NOTE_D6, 220}, {NOTE_C6, 400}
};

static const Note melodyEatBite[] = {
    {NOTE_C6, 35}, {NOTE_G5, 55}, {NOTE_E5, 45}, {NOTE_C5, 65},
    {NOTE_REST, 30}, {NOTE_E5, 45}, {NOTE_G5, 35}
};

static const Note melodyEating[] = {
    {NOTE_C5, 75}, {NOTE_E5, 75}, {NOTE_G5, 90}, {NOTE_REST, 45},
    {NOTE_C5, 75}, {NOTE_E5, 75}, {NOTE_G5, 90}, {NOTE_REST, 45},
    {NOTE_A5, 90}, {NOTE_G5, 90}, {NOTE_A5, 90}, {NOTE_B5, 110},
    {NOTE_C6, 150}, {NOTE_E6, 340}
};

static const Note melodyBombHit[] = {
    {NOTE_DS4, 65}, {NOTE_C4, 65}, {NOTE_A3, 110}
};

static const Note melodyGameOver[] = {
    {NOTE_E5, 200}, {NOTE_DS5, 200}, {NOTE_D5, 200}, {NOTE_CS5, 240}, {NOTE_REST, 70},
    {NOTE_C5, 170}, {NOTE_B4, 170}, {NOTE_A4, 220}, {NOTE_GS4, 220}, {NOTE_A4, 550}
};

static const Note melodyUiBeep[] = {
    {NOTE_A5, 60}
};

static const Note melodyScoreReset[] = {
    {NOTE_E5, 70}, {NOTE_C6, 140}
};

static bool buzzerInitialized = false;
static volatile int pendingCmd = CMD_NONE;

// Stare player curent
static BuzzerSound activeSound = BUZZER_NONE;
static size_t noteIndex = 0;
static bool inGap = false;
static uint16_t pendingGapMs = 0;
static int64_t stepEndTimeMs = 0;
static DisplayState lastDisplayState = NONE;
static bool lowTimeActive = false;

static MelodyDef getMelodyDef(BuzzerSound sound)
{
    switch (sound)
    {
    case BUZZER_STARTUP:     return {melodyStartup,    std::size(melodyStartup),    DUTY_NORMAL,    false};
    case BUZZER_TASK_ALERT:  return {melodyTaskAlert,  std::size(melodyTaskAlert),  DUTY_NORMAL,    false};
    case BUZZER_NIGHTMARE:   return {melodyNightmare,  std::size(melodyNightmare),  DUTY_NIGHTMARE, true};
    case BUZZER_TIME_LOW:    return {melodyTimeLow,    std::size(melodyTimeLow),    DUTY_SUBTLE,    true};
    case BUZZER_SLEEP:       return {melodySleep,      std::size(melodySleep),      DUTY_SLEEP,     false};
    case BUZZER_LOVE:        return {melodyLove,       std::size(melodyLove),       DUTY_LOVE,      false};
    case BUZZER_HAPPY:       return {melodyHappy,      std::size(melodyHappy),      DUTY_HAPPY,     false};
    case BUZZER_SAD:         return {melodySad,        std::size(melodySad),        DUTY_SAD,       false};
    case BUZZER_EAT_BITE:    return {melodyEatBite,    std::size(melodyEatBite),    DUTY_NORMAL,    false};
    case BUZZER_EATING:      return {melodyEating,     std::size(melodyEating),     DUTY_NORMAL,    false};
    case BUZZER_BOMB_HIT:    return {melodyBombHit,    std::size(melodyBombHit),    DUTY_NORMAL,    false};
    case BUZZER_GAME_OVER:   return {melodyGameOver,   std::size(melodyGameOver),   DUTY_NORMAL,    false};
    case BUZZER_UI_BEEP:     return {melodyUiBeep,     std::size(melodyUiBeep),     DUTY_SUBTLE,    false};
    case BUZZER_SCORE_RESET: return {melodyScoreReset, std::size(melodyScoreReset), DUTY_NORMAL,    false};
    default:                 return {nullptr,          0,                           0,              false};
    }
}

static int64_t getTaskRemainingMs()
{
    int64_t now = millis();
    if (currentTask == TASK_HUNGRY_ID)
    {
        if (!eatingGameStarted)
            return -1;
        return (taskStartTime + EATING_PREP_TIME + taskTime) - now;
    }
    return (taskStartTime + taskTime) - now;
}

static void buzzerSilence()
{
    if (!buzzerInitialized)
        return;

    ledc_set_duty(BUZZER_LEDC_MODE, BUZZER_LEDC_CHANNEL, 0);
    ledc_update_duty(BUZZER_LEDC_MODE, BUZZER_LEDC_CHANNEL);
}

static void buzzerTone(uint16_t freq, uint32_t duty)
{
    if (!buzzerInitialized || freq == 0)
    {
        buzzerSilence();
        return;
    }

    ledc_set_freq(BUZZER_LEDC_MODE, BUZZER_LEDC_TIMER, freq);
    ledc_set_duty(BUZZER_LEDC_MODE, BUZZER_LEDC_CHANNEL, duty);
    ledc_update_duty(BUZZER_LEDC_MODE, BUZZER_LEDC_CHANNEL);
}

static uint16_t noteGapMs(uint16_t durationMs)
{
    if (durationMs >= LONG_NOTE_MS)
        return LONG_NOTE_GAP_MS;
    if (durationMs > MED_NOTE_MS)
        return MED_NOTE_GAP_MS;
    return 0;
}

static void startNoteAt(size_t idx, int64_t now)
{
    MelodyDef melody = getMelodyDef(activeSound);
    if (melody.notes == nullptr || idx >= melody.length)
    {
        activeSound = BUZZER_NONE;
        buzzerSilence();
        return;
    }

    const Note &n = melody.notes[idx];
    if (n.freq == NOTE_REST)
    {
        buzzerSilence();
        inGap = true;
        pendingGapMs = 0;
        stepEndTimeMs = now + n.durationMs;
        return;
    }

    // Pauza scurta separa notele consecutive
    uint16_t gap = noteGapMs(n.durationMs);
    buzzerTone(n.freq, melody.duty);
    inGap = false;
    pendingGapMs = gap;
    stepEndTimeMs = now + (n.durationMs - gap);
}

static void playIfNotResuming(BuzzerSound sound, bool resumingFromPrompt)
{
    if (!resumingFromPrompt)
        buzzerPlay(sound);
}

void buzzerInit()
{
    ledc_timer_config_t timerConf = {};
    timerConf.speed_mode = BUZZER_LEDC_MODE;
    timerConf.duty_resolution = BUZZER_LEDC_RES;
    timerConf.timer_num = BUZZER_LEDC_TIMER;
    timerConf.freq_hz = BUZZER_INIT_FREQ_HZ;
    timerConf.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timerConf));

    ledc_channel_config_t channelConf = {};
    channelConf.gpio_num = BUZZER_PIN;
    channelConf.speed_mode = BUZZER_LEDC_MODE;
    channelConf.channel = BUZZER_LEDC_CHANNEL;
    channelConf.timer_sel = BUZZER_LEDC_TIMER;
    channelConf.duty = BUZZER_INIT_DUTY;
    channelConf.hpoint = 0;
    ESP_ERROR_CHECK(ledc_channel_config(&channelConf));

    buzzerInitialized = true;
    buzzerSilence();
}

void buzzerPlay(BuzzerSound sound)
{
    pendingCmd = (sound == BUZZER_NONE) ? CMD_STOP : sound;
}

void buzzerStop()
{
    pendingCmd = CMD_STOP;
}

void buzzerSyncWithGameState()
{
    DisplayState disp = currentDisplayState;

    if (disp != lastDisplayState)
    {
        DisplayState prevDisp = lastDisplayState;
        bool resumingFromPrompt = (prevDisp == CONFIRM_RESETD || prevDisp == RESET_DONED);
        lastDisplayState = disp;
        lowTimeActive = false;

        switch (disp)
        {
        case CONFIRM_RESETD:
            buzzerPlay(BUZZER_UI_BEEP);
            break;
        case RESET_DONED:
            buzzerPlay(BUZZER_SCORE_RESET);
            break;
        case TASKD:
            if (currentTask == 1)
                buzzerPlay(BUZZER_NIGHTMARE);
            else
                playIfNotResuming(BUZZER_TASK_ALERT, resumingFromPrompt);
            break;
        case SLEEPINGD:
            playIfNotResuming(BUZZER_SLEEP, resumingFromPrompt);
            break;
        case LOVINGD:
            playIfNotResuming(BUZZER_LOVE, resumingFromPrompt);
            break;
        case HAPPYD:
            playIfNotResuming(BUZZER_HAPPY, resumingFromPrompt);
            break;
        case LOSINGD:
            playIfNotResuming(BUZZER_SAD, resumingFromPrompt);
            break;
        case GAME_OVERD:
            playIfNotResuming(BUZZER_GAME_OVER, resumingFromPrompt);
            break;
        case IDLED:
        case RESULTSD:
        {
            MelodyDef active = getMelodyDef(activeSound);
            if (active.notes != nullptr && active.loop)
                buzzerStop();
            break;
        }
        default:
            break;
        }
    }

    if (disp == TASKD && currentGameState == TASK)
    {
        int64_t remainingMs = getTaskRemainingMs();
        if (remainingMs > 0 && remainingMs <= LOW_TIME_THRESHOLD_MS)
        {
            if (!lowTimeActive || (activeSound == BUZZER_NONE && pendingCmd <= 0))
            {
                lowTimeActive = true;
                buzzerPlay(BUZZER_TIME_LOW);
            }
        }
    }
}

void buzzerUpdate()
{
    if (!buzzerInitialized)
        return;

    int64_t now = millis();
    int cmd = pendingCmd;

    if (cmd != CMD_NONE)
    {
        pendingCmd = CMD_NONE;

        if (cmd == CMD_STOP)
        {
            activeSound = BUZZER_NONE;
            noteIndex = 0;
            inGap = false;
            pendingGapMs = 0;
            buzzerSilence();
            return;
        }

        activeSound = static_cast<BuzzerSound>(cmd);
        noteIndex = 0;
        startNoteAt(0, now);
        return;
    }

    if (activeSound == BUZZER_NONE || now < stepEndTimeMs)
        return;

    if (!inGap && pendingGapMs > 0)
    {
        buzzerSilence();
        inGap = true;
        stepEndTimeMs = now + pendingGapMs;
        pendingGapMs = 0;
        return;
    }

    MelodyDef melody = getMelodyDef(activeSound);
    if (melody.notes == nullptr || melody.length == 0)
    {
        activeSound = BUZZER_NONE;
        buzzerSilence();
        return;
    }

    noteIndex++;
    if (noteIndex >= melody.length)
    {
        if (melody.loop)
        {
            noteIndex = 0;
            startNoteAt(0, now);
        }
        else
        {
            activeSound = BUZZER_NONE;
            buzzerSilence();
        }
    }
    else
    {
        startNoteAt(noteIndex, now);
    }
}