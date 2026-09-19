#pragma once

/* Each possible state of the buttons for watch */
enum ButtonEvent{
  EVENT_NONE,
  EVENT_CLICK,
  EVENT_HOLD_STARTED,
  EVENT_HOLD_END,   //Button released after hold

};

namespace Input{
  void begin();
  void update();  // is replacing 'handleAppInput()' for now
}