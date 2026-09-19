
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1351.h>
#include <SPI.h>
#include <Arduino.h>

#include "LOADING_ANIM_FRAMES.h"


#define OLED_RST       6     // D5 == GPIO6
#define OLED_DC        43    // D6 == GPIO43
#define OLED_CS        44    // D7 == GPIO44
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  128

extern Adafruit_SSD1351 display = Adafruit_SSD1351(
  SCREEN_WIDTH, SCREEN_HEIGHT,
  &SPI,        // hardware SPI bus
  OLED_CS,
  OLED_DC,
  OLED_RST
);

enum animationEffect{
  ANIM_GLITCH,
  ANIM_TEAR,
  ANIM_CHROME,
  ANIM_REFRESH, 
  
};


/*                 FRAMES & ANIIMATION HELPERS                   */

// No flag frame
static void drawFlagless(void) { display.drawRGBBitmap(0, 19, image_ui_bits, 128, 90); }

// Chromatic aberration frame
static void drawChromeAbberation(void) { display.drawRGBBitmap(0, 24, image_chrome_pixels, 127, 87); }

// FUNCTION: Draws random green static given some density
static void drawStaticNoise(int density){
  for (int i = 0; i < density; i++){
    int x = random(SCREEN_WIDTH);
    int y = random(SCREEN_HEIGHT);

    display.drawPixel(x, y, random(2) ? 0x8F80 : 0x0000);
  }
}

// FUNCTION: draws thin green horizontal lines for "residual" glitch
static void drawScanlineFlicker() {

  for (int i = 0; i < 4; i++) {
    //int y = random(SCREEN_HEIGHT);   // draw at a random y coordinate
    display.fillRect(0, 6, SCREEN_WIDTH, random(5, 20), 0x8F80);
  }
}

// FUNCTION: draws the frame with a few parts horizontally offset for "signal tear"
static void drawScanlineTear(const uint16_t sourceBuffer[]){
  for (int row = 0; row < SCREEN_HEIGHT; row += random(4, 12)){
    int tearOffset = random(-4, 4);
    int stripHeight = random(2, 6);
    display.drawRGBBitmap(tearOffset, row, sourceBuffer + (row*128), 128, stripHeight);
  }
}

namespace Animation{
  // Non-glitch frame
  void drawCleanFrame(void) {
    int xOffset = random(-1, 1);
    int yOffset = random(-1, 1);
    display.drawRGBBitmap((0 + xOffset), (24 + yOffset), image_ui_logo_pixels, 128, 85); 
  }
  
  void begin(){
    display.begin();               // initializes SPI bus + sends SSD1351 init sequence
    display.fillScreen(0x0000);    // clear to black (RGB565: 0x0000 = black)
    drawCleanFrame();
    delay(1000);
  }

  // FUNTION: Cycle through effects at random and display them at random intervals and specific intensities. USES delay() so WILL block other tasks/functions (change when adding more features)
  // EDIT: added 'probability' parameter so animations can only trigger x% of the time depending on the context
  void randomAnimate(int animDelay, int density, int animProbability){
    
    if(random(100) >= animProbability) return;

    animationEffect animation = (animationEffect) random(4);    // Pick a random effect

    switch (animation){
      case ANIM_GLITCH:
        
        drawScanlineTear(image_ui_logo_pixels);
        delay(animDelay);

        drawStaticNoise(density);
        delay(random(20, 80));

        drawScanlineFlicker();
        delay(animDelay);

        display.fillScreen(0x0000);
        break;

      case ANIM_TEAR:
        drawScanlineTear(image_ui_logo_pixels);
        delay(animDelay);

        drawScanlineTear(image_chrome_pixels);
        delay(random(100));

        display.fillScreen(0x0000);
        break;

      case ANIM_CHROME:
        drawChromeAbberation();
        delay(animDelay);

        drawScanlineTear(image_chrome_pixels);
        delay(random(20, 90));

        display.fillScreen(0x0000);
        break;

      case ANIM_REFRESH:
        display.fillScreen(0x0000);
        delay(20);
        break;

    }
    display.fillScreen(0x0000);
    drawCleanFrame();
  } 

  // FUNCTION: Animation played at device wakeup
  void playWakeAnim(){ randomAnimate(random(100), random(400, 500), 90); }

  
  void playSleepAnim(){
    drawScanlineFlicker();
    delay(100);
    drawStaticNoise(random(400, 500));
    display.fillScreen(0x0000);
  }

  // Plays a small animation when scrolling thru menu
  void playNavigateAnim(){
    drawStaticNoise(500);
    delay(50);
    drawScanlineTear(image_ui_bits);
    delay(100);
    drawScanlineFlicker();
    display.fillScreen(0x0000);
    drawCleanFrame();  // Should actually draw the frame of the current menuOption, but I don't have them made yet..
  }


}
