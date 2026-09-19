// Animation.h
#pragma once

// Needed here because main.ino uses these to construct the Adafruit_SSD1351 display object
constexpr int SCREEN_WIDTH  = 128;
constexpr int SCREEN_HEIGHT = 128;

namespace Animation {
  void begin();          // display.begin(), initial clean frame
  void drawCleanFrame();
  void playWakeAnim();
  void playSleepAnim();
  void randomAnimate(int animDelay, int density, int animProbability);
  void playNavigateAnim();
}