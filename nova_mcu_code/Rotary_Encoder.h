
// Credits to Buxtronix for 'state machine approach'
#pragma once

#include "Arduino.h"


#define ENCODER_PIN_A  3     // D2 == CLK pink in breakout (Wokwi stub; will determine what it is labeled at when encoder arrives)
#define ENCODER_SWITCH 4     // D3 = Switch in the encoder
#define ENCODER_PIN_B  5     // D4 == DT pin in breakout 

#define ENABLE_PULLUPS

/* Possible encoder states: No turns, CW or CCW rotation. Will use bit mask to determine any one of these states*/
// NO turns occured
#define DIR_NONE 0x0

// Clockwise step
#define DIR_CW 0x10

// Anti-clockwise step
#define DIR_CCW 0x20

class Rotary
{
  public:
    Rotary(uint8_t, uint8_t);
    // Process pin(s)
    void begin();
    uint8_t read_encoder();

  private:
    uint8_t state;
    uint8_t pin1;
    uint8_t pin2;
};
