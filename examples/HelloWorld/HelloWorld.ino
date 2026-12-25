// ST7796_H7 - Hello World
// G6LBQ  https://g6lbq.blogspot.com/
//
// Colour bars, shapes and the built-in font on a 480 x 320 ST7796S display.
// Default wiring (WeAct MiniSTM32H723VGT6, SPI4):
//   SCK PE12, MOSI PE14, MISO PE13, CS PC5, DC PB1, RST PB0
// To use other pins, edit the ST_xxx defines near the top of ST7796_H7.h.

#include <ST7796_H7.h>

ST7796_H7 tft;

void setup() {
  tft.begin();
  tft.setRotation(1);          // landscape, 480 x 320
  tft.fillScreen(ST_BLACK);

  // Colour bars
  const uint16_t bars[] = { ST_RED, ST_ORANGE, ST_YELLOW, ST_GREEN,
                            ST_CYAN, ST_BLUE, ST_MAGENTA, ST_WHITE };
  for (int i = 0; i < 8; i++) {
    tft.fillRect(i * 60, 0, 60, 80, bars[i]);
  }

  // Shapes
  tft.drawRect(10, 100, 200, 120, ST_WHITE);
  tft.drawLine(10, 100, 209, 219, ST_YELLOW);
  tft.drawCircle(340, 160, 55, ST_CYAN);
  tft.fillRect(300, 120, 80, 80, tft.color565(255, 140, 0));

  // Built-in font: 1 = small, 2 = medium, 4 = large
  tft.setTextFont(4);
  tft.setTextColor(ST_WHITE, ST_BLACK);
  tft.drawString("ST7796_H7 by G6LBQ", 10, 250);
  tft.setTextFont(2);
  tft.setTextColor(ST_GREEN, ST_BLACK);
  tft.drawString("Hello World", 10, 290);
}

void loop() {
  // Count up in the corner, redrawn over its own background
  static uint32_t n = 0;
  tft.setTextFont(2);
  tft.setTextColor(ST_YELLOW, ST_BLACK);
  tft.setCursor(380, 290);
  tft.print(n++);
  delay(250);
}
