#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"


#define BUTTON_A       1     // D0 == GPIO1
#define BUTTON_B       2     // D1 == GPIO2
#define ENCODER_PIN_A  3     // D2 == CLK pink in breakout (Wokwi stub; will determine what it is labeled at when encoder arrives)
#define ENCODER_SWITCH 4     // D3 = Switch in the encoder
#define ENCODER_PIN_B  5     // D4 == DT pin in breakout 
#define BOARD_LED      21


/* Button States */
int button_A_state = 0;
int button_B_state = 0;
int encoder_switch_state = 0;

/* Button 'HELD' states */
bool isButton_A_Held = false;
bool isButton_B_Held = false;

/* Encoder rotation states*/
volatile bool rotatedCW = false;
volatile bool encoderRotated = false;  // Will use for future state machines (havent finished drafting)

/* Button CLICK and HOLD times */
unsigned long click_START_TIME_A = 0;
unsigned long click_START_TIME_B = 0;
unsigned long click_START_TIME_ENCODER = 0;

unsigned long debounceTime = 50;     //in 'ms' unsigned long in ESP32 (probably) is 32-bits (or 4 bytes)
unsigned long buttonHoldTime = 1000;

/* Boot Count: 
Number of times the device wakes up from prolonged rest times (>5 mins) OR initialized for the first time
Might reduce its size for space constraints later
*/
unsigned long bootCount = 0;
unsigned long menuCount = 4;

/* Each possible state of the buttons for watch */
enum ButtonEvent{
  EVENT_NONE,
  EVENT_CLICK,
  EVENT_HOLD_STARTED,
  EVENT_HOLD_END,   //Button released after hold

};

/* Each menu option is like its own “application”. 
  You are either IN ‘app’ or in main menu (navigating/scrolling through)
*/
enum WatchMode{
 MODE_MAIN_MENU,
 MODE_IN_APP
};

/* OVERALL main main options (and faces) for the watch (will add more modes later)
  IDLE: Default state on wake-up. The one from the movie (animation playing is based on bootCount)
  NOVA: Speak to the model
  CLOCK: Clock and time watch face
  REMINDERS: List of reminders, alerts, tasks, etc
*/
enum MenuOption{
  MENU_IDLE,
  MENU_NOVA,
  MENU_TIME,
  MENU_REMINDERS
};

enum NovaState{
  NOVA_IDLE,
  NOVA_RECORDING,
  NOVA_PROCESSING,
  NOVA_ACTION
};

WatchMode currentMode = MODE_MAIN_MENU;
MenuOption currentApp = MENU_IDLE;      // Default to idle watch face on startup (this will be the current selected option)
NovaState currentNovaState = NOVA_IDLE;


/*         FUNCTIONS            */

/* enterSleep(): FUNCTION: 
  Puts the device to sleep after button 'B' is held or prolonged period
  Also designates peripherals capable of waking the device
 */
void enterSleep(){
  /* enable wakeup from LIGHT sleep using GPIO (encoder SWITCH) */
  esp_sleep_enable_gpio_wakeup();

  gpio_wakeup_enable((gpio_num_t)ENCODER_SWITCH, GPIO_INTR_LOW_LEVEL);
  Serial.println("Going to sleep...");
  Serial.flush();
  esp_light_sleep_start();
  
  // Serial ANYTHING is unreliable after this because IDE won't detect that the device AWOKE
  // Serial.println("Awake");

  flashLED(500/4); // To check if we actually woke up

}

/* readEncoder(): FUNCTION or TASK 
 Reads the DT pin on the falling edge of the CLK pin output 
   CANNOT use Serial print because it takes too long and triggers WATCHDOG timer. 
   Use IRAM_ATTR that causes state updates, that way the ISR is quick and doesn't time out

   EDIT: Pulse timing and capture is so important here, skipped pulses might mean we get the wrong direction

*/
void readEncoder() {
  if (digitalRead(ENCODER_PIN_B) == HIGH) { rotatedCW = true; }
  else { rotatedCW = false; }

  encoderRotated = true;
}


/* updateSelectedOption(): FUNCTION: 
 Determine what menu option to navigate to RETURNS: new or current option
  Uses the updated encoder states from readEncoder() 
*/
void updateSelectedOption() {
  if (!encoderRotated) return;

  if (rotatedCW) {
    Serial.println("Rotated CW");
    if (currentApp < (MenuOption)(menuCount - 1)) {
      currentApp = (MenuOption)(currentApp + 1);
    }
  } 
  else {
    Serial.println("Rotated CCW");
    if (currentApp > (MenuOption)0) {
      currentApp = (MenuOption)(currentApp - 1);
    }
  }

  Serial.print("Hover Option: "); Serial.println((int)currentApp);
  encoderRotated = false;
}


/* enterApp(): FUNCTION: Enters the selected app and shows the new watch face on the screen */
void enterApp(MenuOption option) {
  currentApp = option;
  currentMode = MODE_IN_APP;

  switch (option) {
    case MENU_NOVA:
      currentNovaState = NOVA_RECORDING;
      Serial.println("Entering Nova...");
      break;

    case MENU_TIME:
      Serial.println("Showing Clock...");
      break;

    case MENU_REMINDERS:
      Serial.println("Showing Remninders...");
      break;
  }
}

void cancelNova() {
  Serial.println("Cancelling Nova...");
  currentNovaState = NOVA_RECORDING;   // reset for next entry
  exitToMenu();
}

void exitToMenu() {
  currentMode = MODE_MAIN_MENU;
  Serial.println("Back to main menu.");
}


/* NOT compatible with ISR if implemented. Using as crude validation of wakeup from sleep*/
void flashLED(unsigned long LED_flash_time){
  digitalWrite(BOARD_LED, LOW);
  delay(LED_flash_time);
  digitalWrite(BOARD_LED, HIGH);
  delay(LED_flash_time);
}


/* pollButton: FUNCTION 
 Returns the buttonEvent of the specified button.
  Variables: pin number(int), click_START_TIME(unisgned long), isHeld variable (boolean)
*/
ButtonEvent pollButton(int pinNum, unsigned long &clickStartTime, bool isButtonHeld){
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
        flashLED(500);                                          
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


/* handleAppInput(): FUNCTION: delegates button/encoder behavior to apps in the watch*/
void handleAppInput(){
  ButtonEvent A_Event = pollButton(BUTTON_A, click_START_TIME_A, isButton_A_Held);
  ButtonEvent B_Event = pollButton(BUTTON_B, click_START_TIME_B, isButton_B_Held);

  if (B_Event == EVENT_HOLD_STARTED) { enterSleep(); return; }

  if (B_Event == EVENT_CLICK) { handleBack(); }

  if (A_Event == EVENT_HOLD_STARTED && currentMode == MODE_MAIN_MENU) {
    enterApp(MENU_NOVA);          // ONLY from MAIN MENU IDLE  screen
  }

  if (A_Event == EVENT_CLICK) { handleSelect(); }
}

void handleBack(){
  Serial.println("<- Back");
}

void handleSelect(){
  Serial.println("Select");
}

void setup() {
  Serial.begin(115200);

  pinMode(BUTTON_A, INPUT_PULLUP);                                // Pin D0 will read HIGH unless button is pressed (then it will be LOW)
  pinMode(BUTTON_B, INPUT_PULLUP);
  pinMode(ENCODER_SWITCH, INPUT_PULLUP);

  pinMode(BOARD_LED, OUTPUT);
  digitalWrite(BOARD_LED, HIGH);

  pinMode(ENCODER_PIN_A, INPUT_PULLUP);
  pinMode(ENCODER_PIN_B, INPUT_PULLUP);

  /* Using interrupt method to detect rotations? I THINK this interrupt is the same as reg. ones?
    Check rotations by checking the status of the CLK (Encoder_A) pin, THEN checking the status of the DT (Encoder_B) pin
         - If CLK is LOW and we check DT and see that DT is HIGH ==> CW rotation
         - If CLK is LOW and we check DT and see that DT is LOW  ==> CCW rotation ie DT was already low BEFORE CLK
    Interrupt on CLK'S FALLING edge. 
    For this rotary encoder, when nothing is happening, they’re both set to HIGH, 
      when knob is turned, they go down to LOW, one right after the other, then back to HIGH.
  */
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_A), readEncoder, FALLING);
  
  Serial.println("HELLO, < USER >!");
}


void loop() {

  switch (currentMode){
    
    case MODE_MAIN_MENU:
      updateSelectedOption();
      handleAppInput();
      break;
    
    case MODE_IN_APP:
      handleAppInput();
      break;
      
  }

}