// Power.h
#pragma once

namespace Power {
  void enterSleep();
  void notifyUserInteraction();                    // call this instead of touching a variable directly
  bool isIdleTimeExceeded(unsigned long maxIdleMs); // loop() calls this to decide whether to sleep
}