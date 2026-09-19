
#include "Input.h"
#include "Rotary_Encoder.h"
#include "Menu.h"
#include "Power.h"
#include "Animation.h"

#define MAX_IDLE_TIME  60000 // 2 mins = 120000 ms


/* Button States */
int button_A_state = 0;
int button_B_state = 0;
int encoder_switch_state = 0;

unsigned long click_START_TIME_ENCODER = 0;

// Should be in either 'Input.cpp' or 'Menu.cpp' not sure yet
void cancelNova() {
  Serial.println("Cancelling Nova...");
  Menu::currentNovaState = NOVA_RECORDING;   // reset for next entry
  Menu::exitToMenu();
}


void setup() {
  Serial.begin(115200);

  Input::begin();
  Menu::begin();
  Animation::begin();

  /* Using interrupt method to detect rotations? I THINK this interrupt is the same as reg. ones?
    Check rotations by checking the status of the CLK (Encoder_A) pin, THEN checking the status of the DT (Encoder_B) pin
         - If CLK is LOW and we check DT and see that DT is HIGH ==> CW rotation
         - If CLK is LOW and we check DT and see that DT is LOW  ==> CCW rotation ie DT was already low BEFORE CLK
    Interrupt on CLK'S FALLING edge. 
    For this rotary encoder, when nothing is happening, they’re both set to HIGH, 
      when knob is turned, they go down to LOW, one right after the other, then back to HIGH.
  */
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_A), Menu::updateSelectedOption, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_B), Menu::updateSelectedOption, CHANGE);
  
  // Power::last_interaction_time = millis();
  

}


void loop() {

  int idleAnimDelay = random(80);
  int idleAnimDensity = random(200, 300);
  int probability = 2; // 2% chance to glitch

  //randomAnimate(idleAnimDelay, idleAnimDensity, probability);   // Might be annoying after a while lol, so disabled for now

  switch (Menu::currentMode){
    
    case MODE_MAIN_MENU:
      Menu::updateSelectedOption();
      Input::update();
      break;
    
    case MODE_IN_APP:
      Input::update();
      break;
      
  }

  if (Power::isIdleTimeExceeded(MAX_IDLE_TIME)) { Power::enterSleep(); }

  Animation::drawCleanFrame();

}