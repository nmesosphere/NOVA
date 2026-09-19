#include "Input.h"
#include "Menu.h"
#include "Rotary_Encoder.h"
#include "Animation.h"
#include "Power.h"
#include <Arduino.h>

#define BUTTON_A       1     // D0 == GPIO1
#define BUTTON_B       2     // D1 == GPIO2


static const unsigned long debounceTime = 50;     //in 'ms' unsigned long in ESP32 (probably) is 32-bits (or 4 bytes)
static const unsigned long buttonHoldTime = 1000;

/* Button CLICK and HOLD times */
static unsigned long click_START_TIME_A = 0;
static unsigned long click_START_TIME_B = 0;

/* Button 'HELD' states */
static bool isButton_A_Held = false;
static bool isButton_B_Held = false;

/* pollButton: FUNCTION 
 Returns the buttonEvent of the specified button.
  Variables: pin number(int), click_START_TIME(unisgned long), isHeld variable (boolean)
*/
static ButtonEvent pollButton(int pinNum, unsigned long &clickStartTime, bool &isButtonHeld){
  int buttonState = digitalRead(pinNum);
  ButtonEvent event = EVENT_NONE;

  if (buttonState == LOW){
    if (clickStartTime == 0){ clickStartTime = millis(); }

    else if (!isButtonHeld && (millis() - clickStartTime >= buttonHoldTime)) { 
      isButtonHeld = true; 
      event = EVENT_HOLD_STARTED;  // Primarily to see if sleep mode need to be activated (holding 'B')
    }
  }

  else{ // Upon release, click OR hold
    if (isButtonHeld) { event = EVENT_HOLD_END; }                
    
    else if (clickStartTime != 0 && (millis() - clickStartTime > debounceTime)){                                          
        event = EVENT_CLICK;
      }
      clickStartTime = 0;
      isButtonHeld = false;
    }
  
  return event;
}

/* Button A: 'Speech button' and 'Select' Button 
   On 'CLICK': Select menu/option choice
   On 'HOLD': Activate mic/talk to NOVA feature (on release, user's instruction is sent to NOVA)
*/

/* Button B: 'Back' and 'Power off' button (tentative)
   On 'CLICK': Go back to previous state/menu option
   On 'HOLD': enter (LIGHT) sleep state
*/

/* Encoder SWITCH: Used to wake the device from (light) sleep */


void handleBack(){
  Animation::playNavigateAnim();
  if (Menu::currentMode == MODE_IN_APP){
    Menu::exitToMenu();
  }

  Serial.println("<- Back");
}

void handleSelect(){
  Animation::playNavigateAnim();
  Serial.println("Select");

  if (Menu::currentMode == MODE_MAIN_MENU){
    Menu::enterApp(Menu::currentApp);
  }
  
}



/* handleAppInput(): FUNCTION: delegates button/encoder behavior to apps in the watch. Also updates the time since the user last interacted with the device*/
namespace Input{

  // Sets up all the buttons in the device
  void begin(){
    pinMode(BUTTON_A, INPUT_PULLUP);                                // Pin D0 will read HIGH unless button is pressed (then it will be LOW)
    pinMode(BUTTON_B, INPUT_PULLUP);
  }

  // Handles all button interactions
  void update(){
    ButtonEvent A_Event = pollButton(BUTTON_A, click_START_TIME_A, isButton_A_Held);
    ButtonEvent B_Event = pollButton(BUTTON_B, click_START_TIME_B, isButton_B_Held);

    if (A_Event != EVENT_NONE || B_Event != EVENT_NONE) { Power::notifyUserInteraction(); }

    if (B_Event == EVENT_HOLD_STARTED) { Power::enterSleep(); return; }

    if (B_Event == EVENT_CLICK) { handleBack(); }

    if (A_Event == EVENT_HOLD_STARTED && Menu::currentMode == MODE_MAIN_MENU) {
      Menu::enterApp(MENU_NOVA);          // ONLY from MAIN MENU IDLE  screen
    }

    if (A_Event == EVENT_CLICK) { handleSelect(); }
  }

}

  

