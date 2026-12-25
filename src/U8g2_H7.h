// G6LBQ - 2026
// https://g6lbq.blogspot.com/
// U8g2_H7.h — Standalone U8g2 font renderer for ST7796_H7
// No TFT_eSPI, no U8g2_for_TFT_eSPI library needed.
// Drop-in replacement providing the same u8f.setFont/setCursor/print API.
// Include AFTER ST7796_H7.h
//
// The font renderer below is adapted from U8g2_for_TFT_eSPI by Bodmer
// (https://github.com/Bodmer/U8g2_for_TFT_eSPI), itself adapted from
// U8g2_for_Adafruit_GFX by olikraus, under this licence:
//
//   Copyright (c) 2018, olikraus@gmail.com. All rights reserved.
//   Redistribution and use in source and binary forms, with or without
//   modification, are permitted provided that the following conditions are met:
//   * Redistributions of source code must retain the above copyright notice,
//     this list of conditions and the following disclaimer.
//   * Redistributions in binary form must reproduce the above copyright notice,
//     this list of conditions and the following disclaimer in the documentation
//     and/or other materials provided with the distribution.
//   THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//   AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. See
//   THIRD-PARTY-NOTICES.txt for the full text.

#ifndef U8G2_H7_H
#define U8G2_H7_H

#include <Arduino.h>
#include "ST7796_H7.h"

// ---- Compat macros for the renderer ----
#ifndef U8G2_FONT_SECTION
#define U8G2_FONT_SECTION(x)
#endif
#ifndef PROGMEM
#define PROGMEM
#endif

// ---- Font structs (from U8g2_for_TFT_eSPI.h) ----
struct _u8g2_font_info_t {
  uint8_t glyph_cnt, bbx_mode, bits_per_0, bits_per_1;
  uint8_t bits_per_char_width, bits_per_char_height;
  uint8_t bits_per_char_x, bits_per_char_y, bits_per_delta_x;
  int8_t  max_char_width, max_char_height, x_offset, y_offset;
  int8_t  ascent_A, descent_g, ascent_para, descent_para;
  uint16_t start_pos_upper_A, start_pos_lower_a, start_pos_unicode;
};
typedef struct _u8g2_font_info_t u8g2_font_info_t;

struct _u8g2_font_decode_t {
  const uint8_t *decode_ptr;
  int16_t target_x, target_y;
  uint16_t fg_color, bg_color;
  int8_t x, y, glyph_width, glyph_height;
  uint8_t decode_bit_pos, is_transparent, dir;
};
typedef struct _u8g2_font_decode_t u8g2_font_decode_t;

struct _u8g2_font_t {
  ST7796_H7 *tft;
  const uint8_t *font;
  u8g2_font_decode_t font_decode;
  u8g2_font_info_t font_info;
  int8_t glyph_x_offset;
};
typedef struct _u8g2_font_t u8g2_font_t;

// ---- Display pointer used by renderer ----
// _u8_disp removed — display pointer accessed via u8g2->tft in draw function

// ---- Renderer implementation (adapted from U8g2_for_TFT_eSPI.cpp) ----

//========================================================



inline static uint8_t u8g2_font_get_byte(const uint8_t *font, uint8_t offset)
{
  font += offset;
  return (*(font ));  
}

inline static uint16_t u8g2_font_get_word(const uint8_t *font, uint8_t offset) ;
inline static uint16_t u8g2_font_get_word(const uint8_t *font, uint8_t offset)
{
    uint16_t pos;
    font += offset;
    pos = (*(font ));
    font++;
    pos <<= 8;
    pos += (*(font));
    return pos;
}

/*========================================================================*/
/* new font format */
inline void u8g2_read_font_info(u8g2_font_info_t *font_info, const uint8_t *font)
{
  /* offset 0 */
  font_info->glyph_cnt = u8g2_font_get_byte(font, 0);
  font_info->bbx_mode = u8g2_font_get_byte(font, 1);
  font_info->bits_per_0 = u8g2_font_get_byte(font, 2);
  font_info->bits_per_1 = u8g2_font_get_byte(font, 3);
  
  /* offset 4 */
  font_info->bits_per_char_width = u8g2_font_get_byte(font, 4);
  font_info->bits_per_char_height = u8g2_font_get_byte(font, 5);
  font_info->bits_per_char_x = u8g2_font_get_byte(font, 6);
  font_info->bits_per_char_y = u8g2_font_get_byte(font, 7);
  font_info->bits_per_delta_x = u8g2_font_get_byte(font, 8);
  
  /* offset 9 */
  font_info->max_char_width = u8g2_font_get_byte(font, 9);
  font_info->max_char_height = u8g2_font_get_byte(font, 10);
  font_info->x_offset = u8g2_font_get_byte(font, 11);
  font_info->y_offset = u8g2_font_get_byte(font, 12);
  
  /* offset 13 */
  font_info->ascent_A = u8g2_font_get_byte(font, 13);
  font_info->descent_g = u8g2_font_get_byte(font, 14);
  font_info->ascent_para = u8g2_font_get_byte(font, 15);
  font_info->descent_para = u8g2_font_get_byte(font, 16);
  
  /* offset 17 */
  font_info->start_pos_upper_A = u8g2_font_get_word(font, 17);
  font_info->start_pos_lower_a = u8g2_font_get_word(font, 19); 
  
  /* offset 21 */
  font_info->start_pos_unicode = u8g2_font_get_word(font, 21); 
}

inline uint8_t u8g2_GetFontBBXWidth(u8g2_font_t *u8g2)
{
  return u8g2->font_info.max_char_width;    /* new font info structure */
}

inline uint8_t u8g2_GetFontBBXHeight(u8g2_font_t *u8g2)
{
  return u8g2->font_info.max_char_height;   /* new font info structure */
}

inline int8_t u8g2_GetFontBBXOffX(u8g2_font_t *u8g2)
{
  return u8g2->font_info.x_offset;    /* new font info structure */
}

inline int8_t u8g2_GetFontBBXOffY(u8g2_font_t *u8g2)
{
  return u8g2->font_info.y_offset;    /* new font info structure */
}

inline uint8_t u8g2_GetFontCapitalAHeight(u8g2_font_t *u8g2)
{
  return u8g2->font_info.ascent_A;    /* new font info structure */
}

inline static uint8_t u8g2_font_decode_get_unsigned_bits(u8g2_font_decode_t *f, uint8_t cnt) ;
inline static uint8_t u8g2_font_decode_get_unsigned_bits(u8g2_font_decode_t *f, uint8_t cnt) 
{
  uint8_t val;
  uint8_t bit_pos = f->decode_bit_pos;
  uint8_t bit_pos_plus_cnt;
  
  //val = *(f->decode_ptr);
  val = (*(f->decode_ptr ));  
  
  val >>= bit_pos;
  bit_pos_plus_cnt = bit_pos;
  bit_pos_plus_cnt += cnt;
  if ( bit_pos_plus_cnt >= 8 )
  {
    uint8_t s = 8;
    s -= bit_pos;
    f->decode_ptr++;
    //val |= *(f->decode_ptr) << (8-bit_pos);
    val |= (*(f->decode_ptr )) << (s);
    //bit_pos -= 8;
    bit_pos_plus_cnt -= 8;
  }
  val &= (1U<<cnt)-1;
  //bit_pos += cnt;
  
  f->decode_bit_pos = bit_pos_plus_cnt;
  return val;
}


/*
    2 bit --> cnt = 2
      -2,-1,0. 1

    3 bit --> cnt = 3
      -2,-1,0. 1
      -4,-3,-2,-1,0,1,2,3

      if ( x < 0 )
  r = bits(x-1)+1;
    else
  r = bits(x)+1;

*/
/* optimized */
inline static int8_t u8g2_font_decode_get_signed_bits(u8g2_font_decode_t *f, uint8_t cnt) ;
inline static int8_t u8g2_font_decode_get_signed_bits(u8g2_font_decode_t *f, uint8_t cnt)
{
  int8_t v, d;
  v = (int8_t)u8g2_font_decode_get_unsigned_bits(f, cnt);
  d = 1;
  cnt--;
  d <<= cnt;
  v -= d;
  return v;
  //return (int8_t)u8g2_font_decode_get_unsigned_bits(f, cnt) - ((1<<cnt)>>1);
}


inline static int16_t u8g2_add_vector_y(int16_t dy, int8_t x, int8_t y, uint8_t dir) ;
inline static int16_t u8g2_add_vector_y(int16_t dy, int8_t x, int8_t y, uint8_t dir)
{
  switch(dir)
  {
    case 0:
      dy += y;
      break;
    case 1:
      dy += x;
      break;
    case 2:
      dy -= y;
      break;
    default:
      dy -= x;
      break;      
  }
  return dy;
}

inline static int16_t u8g2_add_vector_x(int16_t dx, int8_t x, int8_t y, uint8_t dir) ;
inline static int16_t u8g2_add_vector_x(int16_t dx, int8_t x, int8_t y, uint8_t dir)
{
  switch(dir)
  {
    case 0:
      dx += x;
      break;
    case 1:
      dx -= y;
      break;
    case 2:
      dx -= x;
      break;
    default:
      dx += y;
      break;      
  }
  return dx;
}

inline void u8g2_draw_hv_line(u8g2_font_t *u8g2, int16_t x, int16_t y, int16_t len, uint8_t dir, uint16_t color) ;
inline void u8g2_draw_hv_line(u8g2_font_t *u8g2, int16_t x, int16_t y, int16_t len, uint8_t dir, uint16_t color)
{
  switch(dir)
  {
    case 0:
      if(u8g2->tft) u8g2->tft->drawFastHLine(x,y,len,color);
      break;
    case 1:
      if(u8g2->tft) u8g2->tft->drawFastVLine(x,y,len,color);
      break;
    case 2:
      if(u8g2->tft) u8g2->tft->drawFastHLine(x-len+1,y,len,color);
      break;
    case 3:
      if(u8g2->tft) u8g2->tft->drawFastVLine(x,y-len+1,len,color);
      break;
  }
  
}



/*
  Description:
    Draw a run-length area of the glyph. "len" can have any size and the line
    length has to be wrapped at the glyph border.
  Args:
    len:          Length of the line
    is_foreground     foreground/background?
    u8g2->font_decode.target_x    X position
    u8g2->font_decode.target_y    Y position
    u8g2->font_decode.is_transparent  Transparent mode
  Return:
    -
  Calls:
    u8g2_Draw90Line()
  Called by:
    u8g2_font_decode_glyph()
*/
/* optimized */
inline static void u8g2_font_decode_len(u8g2_font_t *u8g2, uint8_t len, uint8_t is_foreground)
{
  uint8_t cnt;  /* total number of remaining pixels, which have to be drawn */
  uint8_t rem;  /* remaining pixel to the right edge of the glyph */
  uint8_t current;  /* number of pixels, which need to be drawn for the draw procedure */
    /* current is either equal to cnt or equal to rem */
  
  /* local coordinates of the glyph */
  uint8_t lx,ly;
  
  /* target position on the screen */
  int16_t x, y;
  
  u8g2_font_decode_t *decode = &(u8g2->font_decode);
  
  cnt = len;
  
  /* get the local position */
  lx = decode->x;
  ly = decode->y;
  
  for(;;)
  {
    /* calculate the number of pixel to the right edge of the glyph */
    rem = decode->glyph_width;
    rem -= lx;
    
    /* calculate how many pixel to draw. This is either to the right edge */
    /* or lesser, if not enough pixel are left */
    current = rem;
    if ( cnt < rem )
      current = cnt;
    
    
    /* now draw the line, but apply the rotation around the glyph target position */
    //u8g2_font_decode_draw_pixel(u8g2, lx,ly,current, is_foreground);

    /* get target position */
    x = decode->target_x;
    y = decode->target_y;

    /* apply rotation */
    x = u8g2_add_vector_x(x, lx, ly, decode->dir);
    y = u8g2_add_vector_y(y, lx, ly, decode->dir);
    
    /* draw foreground and background (if required) */
    if ( current > 0 )		/* avoid drawing zero length lines, issue #4 */
    {
      if ( is_foreground )
      {
	u8g2_draw_hv_line(u8g2, x, y, current, decode->dir, decode->fg_color);
      }
      else if ( decode->is_transparent == 0 )    
      {
	u8g2_draw_hv_line(u8g2, x, y, current, decode->dir, decode->bg_color);
      }
    }
    
    /* check, whether the end of the run length code has been reached */
    if ( cnt < rem )
      break;
    cnt -= rem;
    lx = 0;
    ly++;
  }
  lx += cnt;
  
  decode->x = lx;
  decode->y = ly;
  
}

inline static void u8g2_font_setup_decode(u8g2_font_t *u8g2, const uint8_t *glyph_data)
{
  u8g2_font_decode_t *decode = &(u8g2->font_decode);
  decode->decode_ptr = glyph_data;
  decode->decode_bit_pos = 0;
  
  /* 8 Nov 2015, this is already done in the glyph data search procedure */
  /*
  decode->decode_ptr += 1;
  decode->decode_ptr += 1;
  */
  
  decode->glyph_width = u8g2_font_decode_get_unsigned_bits(decode, u8g2->font_info.bits_per_char_width);
  decode->glyph_height = u8g2_font_decode_get_unsigned_bits(decode,u8g2->font_info.bits_per_char_height);
  
}


/*
  Description:
    Decode and draw a glyph.
  Args:
    glyph_data:           Pointer to the compressed glyph data of the font
    u8g2->font_decode.target_x    X position
    u8g2->font_decode.target_y    Y position
    u8g2->font_decode.is_transparent  Transparent mode
  Return:
    Width (delta x advance) of the glyph.
  Calls:
    u8g2_font_decode_len()
*/
/* optimized */
inline static int8_t u8g2_font_decode_glyph(u8g2_font_t *u8g2, const uint8_t *glyph_data)
{
  uint8_t a, b;
  int8_t x, y;
  int8_t d;
  int8_t h;
  u8g2_font_decode_t *decode = &(u8g2->font_decode);
    
  u8g2_font_setup_decode(u8g2, glyph_data);
  h = u8g2->font_decode.glyph_height;
  
  x = u8g2_font_decode_get_signed_bits(decode, u8g2->font_info.bits_per_char_x);
  y = u8g2_font_decode_get_signed_bits(decode, u8g2->font_info.bits_per_char_y);
  d = u8g2_font_decode_get_signed_bits(decode, u8g2->font_info.bits_per_delta_x);

  
  if ( decode->glyph_width > 0 )
  {
    decode->target_x = u8g2_add_vector_x(decode->target_x, x, -(h+y), decode->dir);
    decode->target_y = u8g2_add_vector_y(decode->target_y, x, -(h+y), decode->dir);
    //u8g2_add_vector(&(decode->target_x), &(decode->target_y), x, -(h+y), decode->dir);

   
    /* reset local x/y position */
    decode->x = 0;
    decode->y = 0;
    
    /* decode glyph */
    for(;;)
    {
      a = u8g2_font_decode_get_unsigned_bits(decode, u8g2->font_info.bits_per_0);
      b = u8g2_font_decode_get_unsigned_bits(decode, u8g2->font_info.bits_per_1);
      do
      {
        u8g2_font_decode_len(u8g2, a, 0);
        u8g2_font_decode_len(u8g2, b, 1);
      } while( u8g2_font_decode_get_unsigned_bits(decode, 1) != 0 );

      if ( decode->y >= h )
        break;
    }
    
  }
  return d;
}

/*
  Description:
    Find the starting point of the glyph data.
  Args:
    encoding: Encoding (ASCII or Unicode) of the glyph
  Return:
    Address of the glyph data or NULL, if the encoding is not avialable in the font.
*/
inline const uint8_t *u8g2_font_get_glyph_data(u8g2_font_t *u8g2, uint16_t encoding)
{
  const uint8_t *font = u8g2->font;
  font += 23;

  
  if ( encoding <= 255 )
  {
    if ( encoding >= 'a' )
    {
      font += u8g2->font_info.start_pos_lower_a;
    }
    else if ( encoding >= 'A' )
    {
      font += u8g2->font_info.start_pos_upper_A;
    }
    
    for(;;)
    {
      if ( (*(font + 1 )) == 0 )
        break;
      if ( (*(font )) == encoding )
      {
        return font+2;  /* skip encoding and glyph size */
      }
      font += (*(font + 1 ));
    }
  }
  else
  {
    uint16_t e;
    const uint8_t *unicode_lookup_table;
    /* support for the new unicode lookup table */
    
    font += u8g2->font_info.start_pos_unicode;
    unicode_lookup_table = font; 
  
    /* u8g2 issue 596: search for the glyph start in the unicode lookup table */
    do
    {
      font += u8g2_font_get_word(unicode_lookup_table, 0);
      e = u8g2_font_get_word(unicode_lookup_table, 2);
      unicode_lookup_table+=4;
    } while( e < encoding );
    
    /* variable "font" is now updated according to the lookup table */
    
    for(;;)
    {
      e = (*(font ));
      e <<= 8;
      e |= (*(font + 1 ));
      if ( e == 0 )
         break;
      if ( e == encoding )
      {
        return font+3;  /* skip encoding and glyph size */
      }
      font += (*(font + 2 ));
    }  
  }  
  return NULL;
}

inline static int16_t u8g2_font_draw_glyph(u8g2_font_t *u8g2, int16_t x, int16_t y, uint16_t encoding)
{
  int16_t dx = 0;
  u8g2->font_decode.target_x = x;
  u8g2->font_decode.target_y = y;
  //u8g2->font_decode.is_transparent = is_transparent; this is already set
  //u8g2->font_decode.dir = dir;
  const uint8_t *glyph_data = u8g2_font_get_glyph_data(u8g2, encoding);
  if ( glyph_data != NULL )
  {
    dx = u8g2_font_decode_glyph(u8g2, glyph_data);
  }
  return dx;
}


//========================================================

inline uint8_t u8g2_IsGlyph(u8g2_font_t *u8g2, uint16_t requested_encoding)
{
  /* updated to new code */
  if ( u8g2_font_get_glyph_data(u8g2, requested_encoding) != NULL )
    return 1;
  return 0;
}

/* side effect: updates u8g2->font_decode and u8g2->glyph_x_offset */
/* actually u8g2_GetGlyphWidth returns the glyph delta x and glyph width itself is set as side effect */
inline int8_t u8g2_GetGlyphWidth(u8g2_font_t *u8g2, uint16_t requested_encoding)
{
  const uint8_t *glyph_data = u8g2_font_get_glyph_data(u8g2, requested_encoding);
  if ( glyph_data == NULL )
    return 0; 
  
  u8g2_font_setup_decode(u8g2, glyph_data);
  u8g2->glyph_x_offset = u8g2_font_decode_get_signed_bits(&(u8g2->font_decode), u8g2->font_info.bits_per_char_x);
  u8g2_font_decode_get_signed_bits(&(u8g2->font_decode), u8g2->font_info.bits_per_char_y);
  
  /* glyph width is here: u8g2->font_decode.glyph_width */

  return u8g2_font_decode_get_signed_bits(&(u8g2->font_decode), u8g2->font_info.bits_per_delta_x);
}


inline void u8g2_SetFontMode(u8g2_font_t *u8g2, uint8_t is_transparent)
{
  u8g2->font_decode.is_transparent = is_transparent;    // new font procedures
}

inline void u8g2_SetFontDirection(u8g2_font_t *u8g2, uint8_t dir)
{
  u8g2->font_decode.dir = dir;
}



inline int16_t u8g2_DrawGlyph(u8g2_font_t *u8g2, int16_t x, int16_t y, uint16_t encoding)
{
  return u8g2_font_draw_glyph(u8g2, x, y, encoding);
}

inline int16_t u8g2_DrawStr(u8g2_font_t *u8g2, int16_t x, int16_t y, const char *s)
{
  int16_t sum, delta;
  sum = 0;
    
  while( *s != '\0' )
  {
    delta = u8g2_DrawGlyph(u8g2, x, y, *s);
    switch(u8g2->font_decode.dir)
    {
      case 0:
        x += delta;
        break;
      case 1:
        y += delta;
        break;
      case 2:
        x -= delta;
        break;
      case 3:
        y -= delta;
        break;
    }
    sum += delta;    
    s++;
  }
  return sum;
}



inline void u8g2_SetFont(u8g2_font_t *u8g2, const uint8_t  *font)
{
  if ( u8g2->font != font )
  {
    u8g2->font = font;
    u8g2->font_decode.is_transparent = 0; 
    
    u8g2_read_font_info(&(u8g2->font_info), font);
  }
}

inline void u8g2_SetForegroundColor(u8g2_font_t *u8g2, uint16_t fg)
{
  u8g2->font_decode.fg_color = fg;
}

inline void u8g2_SetBackgroundColor(u8g2_font_t *u8g2, uint16_t bg)
{
  u8g2->font_decode.bg_color = bg;
}

//========================================================


/*
  pass a byte from an utf8 encoded string to the utf8 decoder state machine
  returns 
    0x0fffe: no glyph, just continue
    0x0ffff: end of string
    anything else: The decoded encoding
*/

// ---- C++ wrapper class
// ---- C++ wrapper class matching u8f API ----
class U8g2_H7 : public Print {
public:
  u8g2_font_t u8g2;
  int16_t tx = 0, ty = 0;
  uint16_t encoding = 0;
  uint8_t utf8_state = 0;

  void begin(ST7796_H7 &tft) {
    u8g2.tft = &tft;
    u8g2.font = nullptr;
    u8g2.font_decode.fg_color = 0xFFFF;
    u8g2.font_decode.bg_color = 0x0000;
    u8g2.font_decode.is_transparent = 1;
    u8g2.font_decode.dir = 0;
    tx = 0; ty = 0; utf8_state = 0;
  }

  void setFont(const uint8_t *font)       { u8g2_SetFont(&u8g2, font); }
  void setFontMode(uint8_t t)             { u8g2_SetFontMode(&u8g2, t); }
  void setFontDirection(uint8_t d)        { u8g2_SetFontDirection(&u8g2, d); }
  void setForegroundColor(uint16_t fg)    { u8g2_SetForegroundColor(&u8g2, fg); }
  void setBackgroundColor(uint16_t bg)    { u8g2_SetBackgroundColor(&u8g2, bg); }
  void setCursor(int16_t x, int16_t y)   { tx = x; ty = y; utf8_state = 0; }
  int16_t getCursorX()                    { return tx; }
  int16_t getCursorY()                    { return ty; }
  int8_t getFontAscent()                  { return u8g2.font_info.ascent_A; }
  int8_t getFontDescent()                 { return u8g2.font_info.descent_g; }
  int16_t drawGlyph(int16_t x, int16_t y, uint16_t e) { return u8g2_DrawGlyph(&u8g2, x, y, e); }
  int16_t drawStr(int16_t x, int16_t y, const char *s){ return u8g2_DrawStr(&u8g2, x, y, s); }

  // getUTF8Width — measure string width in pixels with current font
  int16_t getUTF8Width(const char *s) {
    if(!u8g2.font || !s) return 0;
    int16_t w = 0;
    while(*s) {
      uint16_t e = 0;
      uint8_t b = (uint8_t)*s++;
      if(b < 128) { e = b; }
      else {
        // Simple UTF8 decode for width measurement
        if(b < 0xE0)      { e = (b&0x1F); if(*s) e=(e<<6)|((uint8_t)*s++&0x3F); }
        else if(b < 0xF0) { e = (b&0x0F); if(*s) e=(e<<6)|((uint8_t)*s++&0x3F); if(*s) e=(e<<6)|((uint8_t)*s++&0x3F); }
      }
      if(e == 0) break;
      int16_t gw = u8g2_GetGlyphWidth(&u8g2, e);
      if(gw > 0) w += gw;
    }
    return w;
  }

  // utf8 decoder
  uint16_t utf8_next(uint8_t b) {
    if (b == 0) return 0x0ffff;
    if (utf8_state == 0) {
      if (b >= 0xc0) {
        if      (b < 0xe0) { utf8_state = 1; encoding = b & 0x1f; }
        else if (b < 0xf0) { utf8_state = 2; encoding = b & 0x0f; }
        else               { utf8_state = 3; encoding = b & 0x07; }
        return 0x0fffe;
      }
      return b;
    }
    encoding <<= 6; encoding |= (b & 0x3f); utf8_state--;
    if (utf8_state != 0) return 0x0fffe;
    return encoding;
  }

  size_t write(uint8_t v) {
    uint16_t e = utf8_next(v);
    if (e == 0x0fffe) return 1;
    if (e == '\n')      { tx = 0; ty += u8g2.font_info.ascent_para - u8g2.font_info.descent_para; }
    else if (e == '\r') { tx = 0; }
    else if (e < 0x0fffe) {
      int16_t delta = drawGlyph(tx, ty, e);
      switch(u8g2.font_decode.dir) {
        case 0: tx += delta; break;
        case 1: ty += delta; break;
        case 2: tx -= delta; break;
        case 3: ty -= delta; break;
      }
    }
    return 1;
  }

  size_t write(const uint8_t *buf, size_t size) {
    size_t cnt = 0;
    while (size--) cnt += write(*buf++);
    return cnt;
  }
};

// Font declarations. The data comes from the U8g2 library (see u8g2_fonts_H7.cpp).
// To use another U8g2 font, declare it the same way in your sketch:
//   extern const uint8_t u8g2_font_ncenB18_tr[];
extern const uint8_t u8g2_font_helvB12_tf[];
extern const uint8_t u8g2_font_helvB14_tf[];
extern const uint8_t u8g2_font_logisoso16_tf[];
extern const uint8_t u8g2_font_logisoso20_tf[];
extern const uint8_t u8g2_font_logisoso32_tf[];
extern const uint8_t u8g2_font_logisoso42_tf[];
extern const uint8_t u8g2_font_fub42_tf[];
extern const uint8_t u8g2_font_fub35_tf[];

#endif // U8G2_H7_H
