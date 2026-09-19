#pragma once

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

namespace Menu{

  extern WatchMode currentMode;
  extern MenuOption currentApp;     // Default to idle watch face on startup (this will be the current selected option)
  extern NovaState currentNovaState;

  void begin();
  void updateSelectedOption();      // was updateSelectedOption()
  void enterApp(MenuOption option);
  void exitToMenu();

}