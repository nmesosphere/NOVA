#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"


#define BUTTON_A       D0     // D0 == GPIO1
#define BUTTON_B       D1     // D1 == GPIO2
#define ENCODER_PIN_A  D2     // D2 == CLK pink in breakout (Wokwi stub; will determine what it is labeled at when encoder arrives)
#define ENCODER_SWITCH D3     // D3 = Switch in the encoder
#define ENCODER_PIN_B  D4     // D4 == DT pin in breakout 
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

unsigned long debounce_time = 50;     //in 'ms' unsigned long in ESP32 (probably) is 32-bits (or 4 bytes)
unsigned long button_hold_time = 1000;


/*         FUNCTIONS            */
/* readEncoder(): FUNCTION or TASK that reads the DT pin on the falling edge of the CLK pin output 
   CANNOT use Serial print because it takes too long and triggers WATCHDOG timer. 
   Use IRAM_ATTR that causes state updates, that way the ISR is quick and doesn't time out

*/
void IRAM_ATTR readEncoder() {
  int dtValue = digitalRead(ENCODER_PIN_B);
  if (dtValue == HIGH) {
    rotatedCW = true;
  }
  else {
    rotatedCW = false;
  }
  encoderRotated = true;
}

/* enterSleep(): FUNCTION*/
void enterSleep(){
 /* enable wakeup from LIGHT sleep using GPIO (encoder SWITCH) */
  esp_sleep_enable_gpio_wakeup();

  /* EDIT: The encoder's SWITCH, which is separate from the quadrature pins A and B, will be used to turn the device back on. 
     Because rotation direction is not determined by a singular pin level, but rather differences in levels between the pins CLK and DT, 
     We have to enable device wakeup when either pin is LOW, direction can be determined later
     TL;DR: If device is asleep, turning encoder in either direction will wake it back up

  */
  gpio_wakeup_enable((gpio_num_t)ENCODER_SWITCH, GPIO_INTR_LOW_LEVEL);
  Serial.println("Going to sleep...");
  Serial.flush();
  esp_light_sleep_start();
  
  // Serial ANYTHING is unreliable after this because IDE won't detect that the device AWOKE
  // Serial.println("Awake");

  flashLED(); // To check if we actually woke up

}

/* NOT compatible with ISR if implemented. Using as crude validation of wakeup from sleep*/
void flashLED(){
  digitalWrite(BOARD_LED, LOW);
  delay(1000);
  digitalWrite(BOARD_LED, HIGH);
  delay(1000);
}


/* Button A: 'Speech button' and 'Select' Button 

   On 'CLICK': Select menu/option choice
   On 'HOLD': Activate mic/talk to NOVA feature (on release, user's instruction is sent to NOVA)
*/
void handle_button_A(){
  button_A_state = digitalRead(BUTTON_A);       // untouched button/switch defaults at a HIGH state
  
  /* Check if button is HELD (> ~1s)*/
  if (button_A_state == LOW) { // Button is pressed
    
    if (click_START_TIME_A == 0) {                                    // Button has NOT been pressed before OR was 'reset' (i.e. released) recently START_TIME should be 0
      click_START_TIME_A = millis();                                  // Record START_TIME to determine whether it was a 'CLICK' or 'HOLD'
    } 
    
    else if (!isButton_A_Held && (millis() - click_START_TIME_A >= button_hold_time)) {    // Button 'A' is HELD
      isButton_A_Held = true;
      Serial.println("RECORDING...");
    }
  } 
  
  else { // Button is released
    if (isButton_A_Held) { Serial.println("PROCESSING..."); }         // Pin D0 now reads HIGH again because the button was released, but now isButtonHeld is TRUE
    
    else if (click_START_TIME_A != 0) {                               // Button 'A' is CLICKED
      if (millis() - click_START_TIME_A > debounce_time){             // Button debounce to determine TRUE CLICKS from electrical button flaws
        Serial.println("Select"); 
      }
    }

    click_START_TIME_A = 0;
    isButton_A_Held = false;

  }
}


/* Button B: 'Back' and 'Power off' button (tentative)

   On 'CLICK': Go back to previous state/menu option
   On 'HOLD': enter (LIGHT) sleep state
*/
void handle_button_B(){
  button_B_state = digitalRead(BUTTON_B);
  
  /* Check if button is HELD (> ~1s)*/
  if (button_B_state == LOW) {
    
    if (click_START_TIME_B == 0) {
      click_START_TIME_B = millis();
    } 
  
    else if (!isButton_B_Held && (millis() - click_START_TIME_B >= 1000)) {    // Button 'B' is HELD
      isButton_B_Held = true;
      enterSleep();
    }
  } 
  
  else { // Button is released
    if (isButton_B_Held) { /* TODO */ }                
    
    else if (click_START_TIME_B != 0) {                                         // Button 'B' is CLICKED
      if (millis() - click_START_TIME_B > debounce_time){  
        // flashLED();                                          
        Serial.println(" < Back "); 
      }
    }

    click_START_TIME_B = 0;
    isButton_B_Held = false;

  }
}

/*
  Encoder SWITCH: Used to wake the device from (light) sleep
*/
void handle_encoder_click(){
  encoder_switch_state = digitalRead(ENCODER_SWITCH);

  if (encoder_switch_state == LOW) { 
    if (click_START_TIME_ENCODER == 0) {
      click_START_TIME_ENCODER = millis();                                    // DURING A CLICK: Record the instant the button signal pulled to LOW
    }
  }

  else { 
    
    if (click_START_TIME_ENCODER != 0){
      if (millis() - click_START_TIME_ENCODER > debounce_time) { Serial.println("Encoder clicked"); }  // Debounce. Check for valid Encoder button press
      click_START_TIME_ENCODER = 0;                                          
    }

  }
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

  /* Using interrupt method to detect rotations
    Check rotations by checking the status of the CLK (Encoder_A) pin, THEN checking the status of the DT (Encoder_B) pin
         - If CLK is LOW and we check DT and see that DT is HIGH ==> CW rotation
         - If CLK is LOW and we check DT and see that DT is LOW  ==> CCW rotation ie DT was already low BEFORE CLK

  */
  /* Will implement encoder code after Button B works */
  //attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_A), readEncoder, FALLING);
  
  Serial.println("");
  Serial.println("Button and Encoder SETUP!");

}


void loop() {

  if (encoderRotated){
    if(rotatedCW){ Serial.println("Rotated CW"); }
    else{ Serial.println("Rotated CCW"); }

    encoderRotated = false;
  }

  handle_button_A();
  handle_button_B();
  handle_encoder_click();
  
}