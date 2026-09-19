#include "Power.h"
#include "Rotary_Encoder.h"
#include "Animation.h"
#include <Arduino.h>

static unsigned long last_interaction_time = 0;
static bool userInteracted = false;

namespace Power{
  
  void notifyUserInteraction() {
    userInteracted = true;
    last_interaction_time = millis();
  }

  bool isIdleTimeExceeded(unsigned long maxIdleMs) {
    if (userInteracted) {
      last_interaction_time = millis();
      userInteracted = false;
    }
    return (millis() - last_interaction_time) > maxIdleMs;
  }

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

    Animation::playSleepAnim();
    esp_light_sleep_start();
    
    last_interaction_time = millis();   // Reset the last interaction time so the device doesnt loop forever into sleep

    Animation::playWakeAnim();

  }
  

}