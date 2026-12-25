// ST7796_H7 - U8g2 fonts
// G6LBQ  https://g6lbq.blogspot.com/
//
// Draws text in U8g2 fonts, including a large VFO-style frequency readout.
// Needs the U8g2 library by olikraus (Arduino Library Manager: "U8g2").
// Default wiring: see the HelloWorld example.

#include <ST7796_H7.h>
#include <U8g2_H7.h>

// Any other U8g2 font can be used by declaring it like this (see the README):
extern const uint8_t u8g2_font_ncenB18_tr[];

ST7796_H7 tft;
U8g2_H7   u8f;

void setup() {
  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(ST_BLACK);

  u8f.begin(tft);
  u8f.setFontMode(1);                 // 1 = transparent, 0 = draw background too
  u8f.setForegroundColor(ST_YELLOW);

  u8f.setFont(u8g2_font_helvB14_tf);
  u8f.setCursor(20, 40);              // the cursor is the text baseline
  u8f.print("VFO A");

  u8f.setFont(u8g2_font_fub42_tf);
  u8f.setForegroundColor(ST_WHITE);
  u8f.setCursor(20, 120);
  u8f.print("14.074.000");

  u8f.setFont(u8g2_font_ncenB18_tr);
  u8f.setForegroundColor(ST_CYAN);
  u8f.setCursor(20, 190);
  u8f.print("Any U8g2 font works");

  // Right-aligned text, using the measured width
  u8f.setFont(u8g2_font_logisoso20_tf);
  u8f.setForegroundColor(ST_GREEN);
  const char* s = "USB  2.4k";
  u8f.setCursor(460 - u8f.getUTF8Width(s), 290);
  u8f.print(s);
}

void loop() {
}
