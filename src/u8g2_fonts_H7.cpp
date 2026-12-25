// G6LBQ - 2026
// https://g6lbq.blogspot.com/
// u8g2_fonts_H7.cpp - links the U8g2 library's font data into your sketch.
//
// U8g2_H7.h draws U8g2 fonts but has its own renderer, and its type names clash
// with the real U8g2 headers, so the two can't be included in the same file.
// This file is the one place <U8g2lib.h> is included. That makes the Arduino
// IDE compile and link the U8g2 library, so the font tables are available.
// The references below are the fonts U8g2_H7.h declares. To use another U8g2
// font, see "Using other fonts" in the README.
#include <U8g2lib.h>
const uint8_t* _font_refs[] = {
    u8g2_font_logisoso16_tf,
    u8g2_font_logisoso20_tf,
    u8g2_font_logisoso32_tf,
    u8g2_font_logisoso42_tf,
    u8g2_font_fub42_tf,
    u8g2_font_fub35_tf,
    u8g2_font_helvB12_tf,
    u8g2_font_helvB14_tf,
};
