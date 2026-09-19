#pragma once

typedef struct{
  
  int16_t x, y, w, h;
  uint8_t radius;

} Container;

typedef struct{
  
  Container dotsArea;
  uint8_t optionCount;
  uint8_t currentIndex;

} OptionIndicator;

typedef struct{

  Container nameArea;
  Container iconArea;
  Container descArea;

  OptionIndicator indicator;

  const char* nameText;
  const char* descText;
  const uint8_t* iconBitmap;

} MenuScreen;