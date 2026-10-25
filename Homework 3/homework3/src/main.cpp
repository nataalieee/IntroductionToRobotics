#include <Arduino.h>
#include "pitches.h"

// pins for leds/buzzer/potemtiometer
const int pot_pin = 34;
const int led_pin = 18; 
const int redled_pin =25;
const int greenled_pin=26;
const int blueled_pin=27;
const int buzzer_pin=23;
const int hb_pin=2;

// values for potentiometer
int potValue=0;
int mapped_value;

// contor for ”heart beast”
int cnt=1;

unsigned long on_first_hb=300; // time for first heart beat on 
unsigned long first_time_hb=200; // time first pause between heart beats
unsigned long on_second_hb=350; // time for second heart beat on
unsigned long second_time_hb=750; // time second pause after two heat beats
unsigned long prev_hb=0; // time previous heart beat

const int serial_interval=500; // time interval for printing the values 
const int time_interval = 20; // time interval for reading the potentiometer
unsigned long prev_time = 0; // previous time for reading potentiometer
unsigned long prev_time_song = 0; // previos time for song
unsigned long pause_between_notes = 0; // interval of time for pause between notes
unsigned long prev_time_serial=0; //previous time for serial debugging

int current_note = 0; // index for musical notes
bool song_played = false; 
bool should_play = false;

// settings for rgb fading between color
const int pwm_freq = 5000;     // frequency 
const int pwm_resolution = 8;  // intensity (0-255)

// short song for the maximal zone
int melody[] = {
  NOTE_D4, NOTE_G4, NOTE_G4, NOTE_A4, NOTE_G4, NOTE_FS4, 
  NOTE_E4, NOTE_A4, NOTE_FS4,NOTE_G4
};

int noteDurations[] = {
  4, 4, 8, 8, 8, 8, 4,4,4,2
};

void set_brightness(int value) {
    analogWrite(led_pin, value);
}
void set_color_rgb(int cod)
{
    int red=0, green=0, blue=0;

    if (cod<128) {
        // fade from blue to yellow
        float ratio=(float)cod/127.0;
        red=(int)(255*ratio); // red from 0 -> 255
        green=(int)(50*ratio); // green from 0 -> 50
        blue=(int)(255*(1.0-ratio)); // blue from 255 -> 0
        
    } else {
        // fade form yellow to red
        float ratio=(float)(cod-128)/127.0;
        red=255; // maximal red
        green=(int)(50*(1.0-ratio)); // green from 50->0
        blue=0; //no blue
    }

    // turning the leds on
    ledcWrite(redled_pin, red);
    ledcWrite(greenled_pin, green);
    ledcWrite(blueled_pin, blue);
}
void play_song(){
    int size = sizeof(melody) / sizeof(int);
    if(current_note>=size) //no  more notes left
    {
        song_played=true;
        noTone(buzzer_pin); // turning the buzzer of
        return;
    }

    unsigned long current_time=millis();
    if(current_time-prev_time_song>=pause_between_notes){
        int noteDuration=1000/noteDurations[current_note];
        tone(buzzer_pin, melody[current_note], noteDuration);// turning the buzzer on
        
        pause_between_notes=noteDuration * 1.30; 
        prev_time_song=current_time;
        
        current_note++;
    }
}
void setup() {
    Serial.begin(115200);
    pinMode(led_pin, OUTPUT);
    pinMode(buzzer_pin, OUTPUT);
    pinMode(hb_pin,OUTPUT);
    // connecing the pins to pwm
    ledcAttach(redled_pin, pwm_freq, pwm_resolution);
    ledcAttach(greenled_pin, pwm_freq, pwm_resolution);
    ledcAttach(blueled_pin, pwm_freq, pwm_resolution);
}

void loop() {
    unsigned long current_time = millis();
    if (current_time-prev_time>=time_interval) {
        potValue=analogRead(pot_pin);// reding the potentiometer
        mapped_value=map(potValue,0,4095,0,255);// mapping the value read into led color intensity interval
        set_brightness(mapped_value);
        set_color_rgb(mapped_value);
        if(mapped_value>=170) should_play=true; // highest zone
        else{ // stopping the song completely 
            should_play=false;
            noTone(buzzer_pin);
            current_note=0;
            song_played=false; 
            pause_between_notes=0;
        }
        prev_time=current_time;
    }
    // check to play just once
    if (should_play && !song_played) {
        play_song();
    }
    if(cnt==1) // first interval on
    {
        digitalWrite(hb_pin,HIGH);
        if(current_time-prev_hb>=on_first_hb)
        {
            digitalWrite(hb_pin,LOW);
            cnt++;
            prev_hb=current_time;
        }
        
    }

    // first pause 
    else if(cnt==2 && current_time-prev_hb>=first_time_hb)
    {
        digitalWrite(hb_pin,HIGH);
        prev_hb=current_time;
        cnt++;
    }
    // second time on
    else if(cnt==3 && current_time-prev_hb>=on_second_hb)
    {
        digitalWrite(hb_pin,LOW);
        prev_hb=current_time;
        cnt++;
    }
    // second time off + reseting the contor
    else if(cnt==4 && current_time-prev_hb>=second_time_hb)
    {
        cnt=1;
        prev_hb=current_time;
    }

    // printing the values twice a second 
    if (current_time - prev_time_serial >= serial_interval) {
        
        String level_pot = "";
        if (potValue < 1365) {
            level_pot = "LOW";
        } else if (potValue < 2730) {
            level_pot = "MEDIUM";
        } else {
            level_pot = "HIGH";
        }

        // printing
        Serial.print("Raw ADC: ");
        Serial.println(potValue);
        Serial.print("PWM: ");
        Serial.println(mapped_value);
        Serial.print("Level: ");
        Serial.println(level_pot);

        prev_time_serial = current_time;
    }

}
