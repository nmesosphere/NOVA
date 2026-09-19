#include  "Rotary_Encoder.h"
#include  <Arduino.h>

// Will use 'FULL STEP' detection, i.e., will only output detection signals when a fulll step has occured (A-B pins went from 0-0, to 1-1)
#define R_START 0x0

// From table 'clockwise rotation' A-B goes like: Start (0-0) -> (1-0) -> (1-1) -> (0-1) -> Start
#define R_CW_FINAL 0x1
#define R_CW_BEGIN 0x2
#define R_CW_NEXT  0x3

// 'Counterclockwise rotation' A-B goes like: Start (0-0) -> (0-1) -> (1-1) -> (1-0) -> Start
#define R_CCW_BEGIN 0x4 // (1- (0-0)) -> (1- (0-1))
#define R_CCW_FINAL 0x5
#define R_CCW_NEXT  0x6


const uint8_t stateTable[7][4]{
  // R_START: takes the output back to 'Start' -> 0-0, because A-B signal flickered from CW to CCW which is "impossible" and thus an invalid rotation detection
  {R_START, R_CW_BEGIN,  R_CCW_BEGIN, R_START},

  // R_CW_FINAL - valid rotation, so we can call 'CW' rotation in this case - (1-1) -> (0-0)
  {R_CW_NEXT,  R_START,  R_CW_FINAL,  R_START | DIR_CW},

  // R_CW_BEGIN
  {R_CW_NEXT,  R_CW_BEGIN,  R_START,     R_START},

  // R_CW_NEXT
  {R_CW_NEXT,  R_CW_BEGIN,  R_CW_FINAL,  R_START},

  // R_CCW_BEGIN
  {R_CCW_NEXT, R_START,     R_CCW_BEGIN, R_START},

  // R_CCW_FINAL - valid rotation, so we can call 'CW' rotation in this case -
  {R_CCW_NEXT, R_CCW_FINAL, R_START,     R_START | DIR_CCW},

  // R_CCW_NEXT
  {R_CCW_NEXT, R_CCW_FINAL, R_CCW_BEGIN, R_START},
};


Rotary::Rotary(uint8_t pinA, uint8_t pinB){
  pin1 = pinA;
  pin2 = pinB;

  pinMode(pin1, INPUT);
  pinMode(pin2, INPUT);

#ifdef ENABLE_PULLUPS
  digitalWrite(pin1, HIGH);
  digitalWrite(pin2, HIGH);
#endif
  // Initialise state to 0-0
  state = R_START;
}

void Rotary::begin(){

  pinMode(ENCODER_SWITCH, INPUT_PULLUP);
  pinMode(ENCODER_PIN_A, INPUT_PULLUP);
  pinMode(ENCODER_PIN_B, INPUT_PULLUP);

}

uint8_t Rotary::read_encoder(){

  // Read the current state of BOTH the A and B pins
  uint8_t pinstate = (digitalRead(pin2) << 1) | digitalRead(pin1);

  // Determine the state 
  state = stateTable[state & 0xf][pinstate];
  return (state & 0x30);                    // Return (DIR_NONE, DIR_CW, or DIR_CCW)

}

