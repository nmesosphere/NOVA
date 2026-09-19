#include "Menu.h"
#include "MenuScreen.h"
#include "Rotary_Encoder.h"

static Rotary rotary = Rotary(ENCODER_PIN_B, ENCODER_PIN_A);
static unsigned long menuCount = 4;
/* Encoder rotation states*/
static uint8_t encoder_final_result = 0;     // Will use for future state machine

namespace Menu{
  WatchMode currentMode = MODE_MAIN_MENU;
  MenuOption currentApp = MENU_IDLE;      // Default to idle watch face on startup (this will be the current selected option)
  NovaState currentNovaState = NOVA_IDLE;

  void begin(){
    rotary.begin();
  }

  /* updateSelectedOption(): FUNCTION: 
  Determine what menu option to navigate to RETURNS: new or current option
  Uses the updated encoder states from read_encoder() 
*/
  void updateSelectedOption(){
    encoder_final_result = rotary.read_encoder();

    // Go UP one menu option if CW (but not beyond LAST menu item)
    if (encoder_final_result == DIR_CW) {
      if (currentApp < (MenuOption)(menuCount - 1)) {
        currentApp = (MenuOption)(currentApp + 1);
      }
    } 

    // Go back one menu option if CCW (but not beyond 0 = Home screen)
    else if  (encoder_final_result == DIR_CCW) {
      if (currentApp > (MenuOption)0) {
        currentApp = (MenuOption)(currentApp - 1);
      }
    }

    // Serial.print("Hover Option: "); Serial.println((int)currentApp);

  }

  /* enterApp(): FUNCTION: Enters the selected app and shows the new watch face on the screen */
  void enterApp(MenuOption option) {
    // currentApp is now 'option';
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
        Serial.println("Showing Reminders...");
        break;
    }

  }

  /* exitToMenu(): FUNCTION: Goes back to Main Menu, from the app -> WIP tho bc will have to edit to accomodate for apps with several levels in them */
  void exitToMenu() {
    currentMode = MODE_MAIN_MENU;
    Serial.println("Back to main menu.");
  }

}

//                    MENU SCREENS                      //
static const MenuScreen screens[] = {
  {   // MAIN MENU LANDING SCREEN - No border on the NameArea text
    .nameArea = {8, 5, 118, 20, 0},
    .iconArea = {30, 40, 68, 50, 0},
    .descArea = {8, 95, 108, 28, 14},

    .indicator = {.dotsArea = {8, 90, 108, 8}, .optionCount = menuCount, .currentIndex = 0},

    .nameText = "PROJECT: BOOTLEG",
    .iconBitmap = bootleg_logo,
    .descText = "DESTINATION: E-616"
  },

  {   // NOVA SCREEN
    .nameArea = {66, 5, 118, 20, 0},
    .iconArea = {30, 40, 68, 50, 0},
    .descArea = {8, 95, 108, 28, 14},

    .indicator = {.dotsArea = {8, 90, 108, 8}, .optionCount = menuCount, .currentIndex = Menu::currentApp},

    .nameText = "NOVA",
    .iconBitmap = bootleg_logo,
    .descText = "HELLO !"
  }

};