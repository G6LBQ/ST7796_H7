// ============================================================================
// ST7796_H7.h  —  ST7796S 3.5" IPS display driver for WeAct MiniSTM32H723VGT6
// ============================================================================
// G6LBQ  https://g6lbq.blogspot.com/  https://github.com/G6LBQ
// Defaults to SPIClass(PE14, PE13, PE12), SPI4 on the H723. Other pins can be
// set with the ST_xxx defines below. Needs only the STM32duino core and SPI.
//
// Provides much of the TFT_eSPI API, so code written for TFT_eSPI needs only
// minimal changes:
//   fillScreen(colour)
//   fillRect(x, y, w, h, colour)
//   drawRect(x, y, w, h, colour)
//   drawLine(x0, y0, x1, y1, colour)
//   drawFastHLine(x, y, w, colour)
//   drawFastVLine(x, y, h, colour)
//   drawPixel(x, y, colour)
//   setTextFont(n)           — fonts 2 and 4 use Adafruit GFX bitmaps
//   setTextColor(fg, bg)
//   setCursor(x, y)
//   print(str) / println(str)
//   drawString(str, x, y)
//   textWidth(str)
//   fontHeight(n)
//   pushImage(x, y, w, h, data)   — RGB565 array
//   setRotation(r)
//   setWindow(x0, y0, x1, y1)
//   startWrite() / endWrite()
//   _width / _height
//
// TFT_eSprite-equivalent: ST7796_Sprite — create with pointer to ST7796_H7
//   createSprite(w, h)
//   deleteSprite()
//   fillSprite(colour)
//   fillRect / drawLine / drawPixel / setCursor / setTextColor / print
//   setTextFont(n)
//   pushSprite(x, y)
//
// Colour helpers (RGB888 → RGB565)
//   colour565(r, g, b)
//
// Usage:
//   #include "ST7796_H7.h"
//   ST7796_H7 tft;
//   void setup() { tft.begin(); tft.setRotation(1); tft.fillScreen(ST_BLACK); }
// ============================================================================

#ifndef ST7796_H7_H
#define ST7796_H7_H
#include <Arduino.h>
#include <SPI.h>

// ---- Pin definitions (WeAct H723 / SPI4) ------------------------------------
// Defaults suit the WeAct MiniSTM32H723VGT6 (SPI4). To use other pins, edit
// these lines, or define them before the library is compiled (for example with
// -D build flags). Any pins that form a hardware SPI bus on your chip will work.
#ifndef ST_MOSI
#define ST_MOSI   PE14
#endif
#ifndef ST_MISO
#define ST_MISO   PE13
#endif
#ifndef ST_SCK
#define ST_SCK    PE12
#endif
#ifndef ST_CS
#define ST_CS     PC5
#endif
#ifndef ST_DC
#define ST_DC     PB1
#endif
#ifndef ST_RST
#define ST_RST    PB0
#endif
#ifndef ST_SPEED
#define ST_SPEED  40000000UL
#endif

// Output edge speed (OSPEEDR) for the display pins SCK, MOSI, CS and DC.
// The core leaves SPI pins on a fast setting, and the sharp edges can radiate
// into a nearby receiver as HF birdies. Slower edges mean less hash: the
// firmware stand-in for series resistors in the SPI lines.
//   0 = low   1 = medium   2 = high   3 = very high (fastest edges)
// If the screen shows garbled/missing pixels, go up one step, or lower ST_SPEED.
#ifndef ST_PIN_SPEED
#define ST_PIN_SPEED 1
#endif

// ---- Colour constants --------------------------------------------------------
#define ST_BLACK   0x0000
#define ST_WHITE   0xFFFF
#define ST_RED     0xF800
#define ST_GREEN   0x07E0
#define ST_BLUE    0x001F
#define ST_CYAN    0x07FF
#define ST_MAGENTA 0xF81F
#define ST_YELLOW  0xFFE0
#define ST_ORANGE  0xFD20

// TFT_eSPI compatible aliases
#define TFT_BLACK   ST_BLACK
#define TFT_WHITE   ST_WHITE
#define TFT_RED     ST_RED
#define TFT_GREEN   ST_GREEN
#define TFT_BLUE    ST_BLUE
#define TFT_CYAN    ST_CYAN
#define TFT_MAGENTA ST_MAGENTA
#define TFT_YELLOW  ST_YELLOW
#define TFT_ORANGE  ST_ORANGE
#define TFT_NAVY     0x000F
#define TFT_DARKGREEN 0x03E0
#define TFT_DARKCYAN  0x03EF
#define TFT_MAROON    0x7800
#define TFT_PURPLE    0x780F
#define TFT_OLIVE     0x7BE0
#define TFT_LIGHTGREY 0xC618
#define TFT_DARKGREY  0x7BEF

// ---- ST7796S commands --------------------------------------------------------
#define ST_SWRESET  0x01
#define ST_SLPOUT   0x11
#define ST_NORON    0x13
#define ST_INVOFF   0x20
#define ST_INVON    0x21
#define ST_DISPON   0x29
#define ST_CASET    0x2A
#define ST_RASET    0x2B
#define ST_RAMWR    0x2C
#define ST_MADCTL   0x36
#define ST_COLMOD   0x3A

// ---- Transfer buffer ---------------------------------------------------------
#define ST_BUF_PIXELS 256
extern uint16_t _st_tx[ST_BUF_PIXELS];
extern uint16_t _st_rx[ST_BUF_PIXELS];

// ---- SPI4 instance -----------------------------------------------------------
extern SPIClass* _st_spi_ptr;

// ---- Inline low-level helpers ------------------------------------------------
// CS and DC are toggled by writing the GPIO BSRR register directly (much
// faster than digitalWrite). The port and bit are looked up from ST_CS/ST_DC
// once, in begin(), so changing the pin defines above is all that's needed.
extern GPIO_TypeDef* _st_cs_port;
extern GPIO_TypeDef* _st_dc_port;
extern uint32_t      _st_cs_mask;
extern uint32_t      _st_dc_mask;
static inline void _st_cs_lo()  { _st_cs_port->BSRR = _st_cs_mask << 16; }
static inline void _st_cs_hi()  { _st_cs_port->BSRR = _st_cs_mask;       }
static inline void _st_dc_cmd() { _st_dc_port->BSRR = _st_dc_mask << 16; }
static inline void _st_dc_dat() { _st_dc_port->BSRR = _st_dc_mask;       }

// Sets a pin's output edge speed (GPIO OSPEEDR): 0 low ... 3 very high.
static inline void _st_set_pin_speed(uint32_t pin, uint32_t speed) {
    PinName pn = digitalPinToPinName(pin);
    GPIO_TypeDef* port = get_GPIO_Port(STM_PORT(pn));
    uint32_t n = STM_PIN(pn);
    port->OSPEEDR = (port->OSPEEDR & ~(3UL << (n * 2))) | ((speed & 3UL) << (n * 2));
}

static void _st_write_cmd(uint8_t cmd) {
    _st_dc_cmd(); _st_cs_lo();
    _st_spi_ptr->transfer(cmd);
    _st_cs_hi();
}
static void _st_write_dat(uint8_t dat) {
    _st_dc_dat(); _st_cs_lo();
    _st_spi_ptr->transfer(dat);
    _st_cs_hi();
}
static void _st_write_cmd_dat(uint8_t cmd, uint8_t dat) {
    _st_write_cmd(cmd); _st_write_dat(dat);
}

// Send a solid colour block to the current window — fast buffered path
static void _st_flood(uint16_t colour, uint32_t count) {
    uint16_t sw = (colour >> 8) | (colour << 8);  // byte-swap for MSB-first SPI
    if ((sw >> 8) == (sw & 0xFF)) {
        memset(_st_tx, sw & 0xFF, ST_BUF_PIXELS * 2);
    } else {
        for (int i = 0; i < ST_BUF_PIXELS; i++) _st_tx[i] = sw;
    }
    _st_dc_dat(); _st_cs_lo();
    while (count > 0) {
        uint32_t n = (count > ST_BUF_PIXELS) ? ST_BUF_PIXELS : count;
        _st_spi_ptr->transfer((uint8_t*)_st_tx, (uint8_t*)_st_rx, n * 2);
        count -= n;
    }
    _st_cs_hi();
}

// Send an arbitrary RGB565 pixel buffer (already MSB-first from user)
static void _st_blit(const uint16_t* data, uint32_t count) {
    _st_dc_dat(); _st_cs_lo();
    uint32_t remaining = count;
    while (remaining > 0) {
        uint32_t n = (remaining > ST_BUF_PIXELS) ? ST_BUF_PIXELS : remaining;
        for (uint32_t i = 0; i < n; i++) {
            uint16_t p = data[i];
            _st_tx[i] = (p >> 8) | (p << 8);
        }
        _st_spi_ptr->transfer((uint8_t*)_st_tx, (uint8_t*)_st_rx, n * 2);
        data      += n;
        remaining -= n;
    }
    _st_cs_hi();
}

// Send pixels without byte-swapping (for bitmaps already in display byte order)
static void _st_blit_raw(const uint16_t* data, uint32_t count) {
    _st_dc_dat(); _st_cs_lo();
    uint32_t remaining = count;
    while (remaining > 0) {
        uint32_t n = (remaining > ST_BUF_PIXELS) ? ST_BUF_PIXELS : remaining;
        memcpy(_st_tx, data, n * 2);
        _st_spi_ptr->transfer((uint8_t*)_st_tx, (uint8_t*)_st_rx, n * 2);
        data      += n;
        remaining -= n;
    }
    _st_cs_hi();
}


// ============================================================================
// Minimal GFX font support — Font 2 (small) and Font 4 (medium)
// We embed just the glyph metrics; actual bitmaps come from the GFX glcdfont
// ============================================================================

// Built-in 5×7 GLCD font (same as TFT_eSPI font 1 / Adafruit GFX default)
// Embedded 5x7 GLCD font (from Adafruit GFX library)
// This is the 'classic' fixed-space bitmap font for Adafruit_GFX since 1.0.
// See gfxfont.h for newer custom bitmap font info.
// Copyright (c) 2012 Adafruit Industries. All rights reserved. BSD licence:
// see THIRD-PARTY-NOTICES.txt for the full text.

#ifndef FONT5X7_H
#define FONT5X7_H

#ifndef PROGMEM
#define PROGMEM
#endif

// Standard ASCII 5x7 font

static const unsigned char font[] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x3E, 0x5B, 0x4F, 0x5B, 0x3E, 0x3E, 0x6B,
    0x4F, 0x6B, 0x3E, 0x1C, 0x3E, 0x7C, 0x3E, 0x1C, 0x18, 0x3C, 0x7E, 0x3C,
    0x18, 0x1C, 0x57, 0x7D, 0x57, 0x1C, 0x1C, 0x5E, 0x7F, 0x5E, 0x1C, 0x00,
    0x18, 0x3C, 0x18, 0x00, 0xFF, 0xE7, 0xC3, 0xE7, 0xFF, 0x00, 0x18, 0x24,
    0x18, 0x00, 0xFF, 0xE7, 0xDB, 0xE7, 0xFF, 0x30, 0x48, 0x3A, 0x06, 0x0E,
    0x26, 0x29, 0x79, 0x29, 0x26, 0x40, 0x7F, 0x05, 0x05, 0x07, 0x40, 0x7F,
    0x05, 0x25, 0x3F, 0x5A, 0x3C, 0xE7, 0x3C, 0x5A, 0x7F, 0x3E, 0x1C, 0x1C,
    0x08, 0x08, 0x1C, 0x1C, 0x3E, 0x7F, 0x14, 0x22, 0x7F, 0x22, 0x14, 0x5F,
    0x5F, 0x00, 0x5F, 0x5F, 0x06, 0x09, 0x7F, 0x01, 0x7F, 0x00, 0x66, 0x89,
    0x95, 0x6A, 0x60, 0x60, 0x60, 0x60, 0x60, 0x94, 0xA2, 0xFF, 0xA2, 0x94,
    0x08, 0x04, 0x7E, 0x04, 0x08, 0x10, 0x20, 0x7E, 0x20, 0x10, 0x08, 0x08,
    0x2A, 0x1C, 0x08, 0x08, 0x1C, 0x2A, 0x08, 0x08, 0x1E, 0x10, 0x10, 0x10,
    0x10, 0x0C, 0x1E, 0x0C, 0x1E, 0x0C, 0x30, 0x38, 0x3E, 0x38, 0x30, 0x06,
    0x0E, 0x3E, 0x0E, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5F,
    0x00, 0x00, 0x00, 0x07, 0x00, 0x07, 0x00, 0x14, 0x7F, 0x14, 0x7F, 0x14,
    0x24, 0x2A, 0x7F, 0x2A, 0x12, 0x23, 0x13, 0x08, 0x64, 0x62, 0x36, 0x49,
    0x56, 0x20, 0x50, 0x00, 0x08, 0x07, 0x03, 0x00, 0x00, 0x1C, 0x22, 0x41,
    0x00, 0x00, 0x41, 0x22, 0x1C, 0x00, 0x2A, 0x1C, 0x7F, 0x1C, 0x2A, 0x08,
    0x08, 0x3E, 0x08, 0x08, 0x00, 0x80, 0x70, 0x30, 0x00, 0x08, 0x08, 0x08,
    0x08, 0x08, 0x00, 0x00, 0x60, 0x60, 0x00, 0x20, 0x10, 0x08, 0x04, 0x02,
    0x3E, 0x51, 0x49, 0x45, 0x3E, 0x00, 0x42, 0x7F, 0x40, 0x00, 0x72, 0x49,
    0x49, 0x49, 0x46, 0x21, 0x41, 0x49, 0x4D, 0x33, 0x18, 0x14, 0x12, 0x7F,
    0x10, 0x27, 0x45, 0x45, 0x45, 0x39, 0x3C, 0x4A, 0x49, 0x49, 0x31, 0x41,
    0x21, 0x11, 0x09, 0x07, 0x36, 0x49, 0x49, 0x49, 0x36, 0x46, 0x49, 0x49,
    0x29, 0x1E, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x40, 0x34, 0x00, 0x00,
    0x00, 0x08, 0x14, 0x22, 0x41, 0x14, 0x14, 0x14, 0x14, 0x14, 0x00, 0x41,
    0x22, 0x14, 0x08, 0x02, 0x01, 0x59, 0x09, 0x06, 0x3E, 0x41, 0x5D, 0x59,
    0x4E, 0x7C, 0x12, 0x11, 0x12, 0x7C, 0x7F, 0x49, 0x49, 0x49, 0x36, 0x3E,
    0x41, 0x41, 0x41, 0x22, 0x7F, 0x41, 0x41, 0x41, 0x3E, 0x7F, 0x49, 0x49,
    0x49, 0x41, 0x7F, 0x09, 0x09, 0x09, 0x01, 0x3E, 0x41, 0x41, 0x51, 0x73,
    0x7F, 0x08, 0x08, 0x08, 0x7F, 0x00, 0x41, 0x7F, 0x41, 0x00, 0x20, 0x40,
    0x41, 0x3F, 0x01, 0x7F, 0x08, 0x14, 0x22, 0x41, 0x7F, 0x40, 0x40, 0x40,
    0x40, 0x7F, 0x02, 0x1C, 0x02, 0x7F, 0x7F, 0x04, 0x08, 0x10, 0x7F, 0x3E,
    0x41, 0x41, 0x41, 0x3E, 0x7F, 0x09, 0x09, 0x09, 0x06, 0x3E, 0x41, 0x51,
    0x21, 0x5E, 0x7F, 0x09, 0x19, 0x29, 0x46, 0x26, 0x49, 0x49, 0x49, 0x32,
    0x03, 0x01, 0x7F, 0x01, 0x03, 0x3F, 0x40, 0x40, 0x40, 0x3F, 0x1F, 0x20,
    0x40, 0x20, 0x1F, 0x3F, 0x40, 0x38, 0x40, 0x3F, 0x63, 0x14, 0x08, 0x14,
    0x63, 0x03, 0x04, 0x78, 0x04, 0x03, 0x61, 0x59, 0x49, 0x4D, 0x43, 0x00,
    0x7F, 0x41, 0x41, 0x41, 0x02, 0x04, 0x08, 0x10, 0x20, 0x00, 0x41, 0x41,
    0x41, 0x7F, 0x04, 0x02, 0x01, 0x02, 0x04, 0x40, 0x40, 0x40, 0x40, 0x40,
    0x00, 0x03, 0x07, 0x08, 0x00, 0x20, 0x54, 0x54, 0x78, 0x40, 0x7F, 0x28,
    0x44, 0x44, 0x38, 0x38, 0x44, 0x44, 0x44, 0x28, 0x38, 0x44, 0x44, 0x28,
    0x7F, 0x38, 0x54, 0x54, 0x54, 0x18, 0x00, 0x08, 0x7E, 0x09, 0x02, 0x18,
    0xA4, 0xA4, 0x9C, 0x78, 0x7F, 0x08, 0x04, 0x04, 0x78, 0x00, 0x44, 0x7D,
    0x40, 0x00, 0x20, 0x40, 0x40, 0x3D, 0x00, 0x7F, 0x10, 0x28, 0x44, 0x00,
    0x00, 0x41, 0x7F, 0x40, 0x00, 0x7C, 0x04, 0x78, 0x04, 0x78, 0x7C, 0x08,
    0x04, 0x04, 0x78, 0x38, 0x44, 0x44, 0x44, 0x38, 0xFC, 0x18, 0x24, 0x24,
    0x18, 0x18, 0x24, 0x24, 0x18, 0xFC, 0x7C, 0x08, 0x04, 0x04, 0x08, 0x48,
    0x54, 0x54, 0x54, 0x24, 0x04, 0x04, 0x3F, 0x44, 0x24, 0x3C, 0x40, 0x40,
    0x20, 0x7C, 0x1C, 0x20, 0x40, 0x20, 0x1C, 0x3C, 0x40, 0x30, 0x40, 0x3C,
    0x44, 0x28, 0x10, 0x28, 0x44, 0x4C, 0x90, 0x90, 0x90, 0x7C, 0x44, 0x64,
    0x54, 0x4C, 0x44, 0x00, 0x08, 0x36, 0x41, 0x00, 0x00, 0x00, 0x77, 0x00,
    0x00, 0x00, 0x41, 0x36, 0x08, 0x00, 0x02, 0x01, 0x02, 0x04, 0x02, 0x3C,
    0x26, 0x23, 0x26, 0x3C, 0x1E, 0xA1, 0xA1, 0x61, 0x12, 0x3A, 0x40, 0x40,
    0x20, 0x7A, 0x38, 0x54, 0x54, 0x55, 0x59, 0x21, 0x55, 0x55, 0x79, 0x41,
    0x22, 0x54, 0x54, 0x78, 0x42, // a-umlaut
    0x21, 0x55, 0x54, 0x78, 0x40, 0x20, 0x54, 0x55, 0x79, 0x40, 0x0C, 0x1E,
    0x52, 0x72, 0x12, 0x39, 0x55, 0x55, 0x55, 0x59, 0x39, 0x54, 0x54, 0x54,
    0x59, 0x39, 0x55, 0x54, 0x54, 0x58, 0x00, 0x00, 0x45, 0x7C, 0x41, 0x00,
    0x02, 0x45, 0x7D, 0x42, 0x00, 0x01, 0x45, 0x7C, 0x40, 0x7D, 0x12, 0x11,
    0x12, 0x7D, // A-umlaut
    0xF0, 0x28, 0x25, 0x28, 0xF0, 0x7C, 0x54, 0x55, 0x45, 0x00, 0x20, 0x54,
    0x54, 0x7C, 0x54, 0x7C, 0x0A, 0x09, 0x7F, 0x49, 0x32, 0x49, 0x49, 0x49,
    0x32, 0x3A, 0x44, 0x44, 0x44, 0x3A, // o-umlaut
    0x32, 0x4A, 0x48, 0x48, 0x30, 0x3A, 0x41, 0x41, 0x21, 0x7A, 0x3A, 0x42,
    0x40, 0x20, 0x78, 0x00, 0x9D, 0xA0, 0xA0, 0x7D, 0x3D, 0x42, 0x42, 0x42,
    0x3D, // O-umlaut
    0x3D, 0x40, 0x40, 0x40, 0x3D, 0x3C, 0x24, 0xFF, 0x24, 0x24, 0x48, 0x7E,
    0x49, 0x43, 0x66, 0x2B, 0x2F, 0xFC, 0x2F, 0x2B, 0xFF, 0x09, 0x29, 0xF6,
    0x20, 0xC0, 0x88, 0x7E, 0x09, 0x03, 0x20, 0x54, 0x54, 0x79, 0x41, 0x00,
    0x00, 0x44, 0x7D, 0x41, 0x30, 0x48, 0x48, 0x4A, 0x32, 0x38, 0x40, 0x40,
    0x22, 0x7A, 0x00, 0x7A, 0x0A, 0x0A, 0x72, 0x7D, 0x0D, 0x19, 0x31, 0x7D,
    0x26, 0x29, 0x29, 0x2F, 0x28, 0x26, 0x29, 0x29, 0x29, 0x26, 0x30, 0x48,
    0x4D, 0x40, 0x20, 0x38, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08,
    0x38, 0x2F, 0x10, 0xC8, 0xAC, 0xBA, 0x2F, 0x10, 0x28, 0x34, 0xFA, 0x00,
    0x00, 0x7B, 0x00, 0x00, 0x08, 0x14, 0x2A, 0x14, 0x22, 0x22, 0x14, 0x2A,
    0x14, 0x08, 0x55, 0x00, 0x55, 0x00, 0x55, // #176 (25% block) missing in old
                                              // code
    0xAA, 0x55, 0xAA, 0x55, 0xAA,             // 50% block
    0xFF, 0x55, 0xFF, 0x55, 0xFF,             // 75% block
    0x00, 0x00, 0x00, 0xFF, 0x00, 0x10, 0x10, 0x10, 0xFF, 0x00, 0x14, 0x14,
    0x14, 0xFF, 0x00, 0x10, 0x10, 0xFF, 0x00, 0xFF, 0x10, 0x10, 0xF0, 0x10,
    0xF0, 0x14, 0x14, 0x14, 0xFC, 0x00, 0x14, 0x14, 0xF7, 0x00, 0xFF, 0x00,
    0x00, 0xFF, 0x00, 0xFF, 0x14, 0x14, 0xF4, 0x04, 0xFC, 0x14, 0x14, 0x17,
    0x10, 0x1F, 0x10, 0x10, 0x1F, 0x10, 0x1F, 0x14, 0x14, 0x14, 0x1F, 0x00,
    0x10, 0x10, 0x10, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x1F, 0x10, 0x10, 0x10,
    0x10, 0x1F, 0x10, 0x10, 0x10, 0x10, 0xF0, 0x10, 0x00, 0x00, 0x00, 0xFF,
    0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0xFF, 0x10, 0x00,
    0x00, 0x00, 0xFF, 0x14, 0x00, 0x00, 0xFF, 0x00, 0xFF, 0x00, 0x00, 0x1F,
    0x10, 0x17, 0x00, 0x00, 0xFC, 0x04, 0xF4, 0x14, 0x14, 0x17, 0x10, 0x17,
    0x14, 0x14, 0xF4, 0x04, 0xF4, 0x00, 0x00, 0xFF, 0x00, 0xF7, 0x14, 0x14,
    0x14, 0x14, 0x14, 0x14, 0x14, 0xF7, 0x00, 0xF7, 0x14, 0x14, 0x14, 0x17,
    0x14, 0x10, 0x10, 0x1F, 0x10, 0x1F, 0x14, 0x14, 0x14, 0xF4, 0x14, 0x10,
    0x10, 0xF0, 0x10, 0xF0, 0x00, 0x00, 0x1F, 0x10, 0x1F, 0x00, 0x00, 0x00,
    0x1F, 0x14, 0x00, 0x00, 0x00, 0xFC, 0x14, 0x00, 0x00, 0xF0, 0x10, 0xF0,
    0x10, 0x10, 0xFF, 0x10, 0xFF, 0x14, 0x14, 0x14, 0xFF, 0x14, 0x10, 0x10,
    0x10, 0x1F, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x10, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xFF, 0xFF, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0x38, 0x44, 0x44,
    0x38, 0x44, 0xFC, 0x4A, 0x4A, 0x4A, 0x34, // sharp-s or beta
    0x7E, 0x02, 0x02, 0x06, 0x06, 0x02, 0x7E, 0x02, 0x7E, 0x02, 0x63, 0x55,
    0x49, 0x41, 0x63, 0x38, 0x44, 0x44, 0x3C, 0x04, 0x40, 0x7E, 0x20, 0x1E,
    0x20, 0x06, 0x02, 0x7E, 0x02, 0x02, 0x99, 0xA5, 0xE7, 0xA5, 0x99, 0x1C,
    0x2A, 0x49, 0x2A, 0x1C, 0x4C, 0x72, 0x01, 0x72, 0x4C, 0x30, 0x4A, 0x4D,
    0x4D, 0x30, 0x30, 0x48, 0x78, 0x48, 0x30, 0xBC, 0x62, 0x5A, 0x46, 0x3D,
    0x3E, 0x49, 0x49, 0x49, 0x00, 0x7E, 0x01, 0x01, 0x01, 0x7E, 0x2A, 0x2A,
    0x2A, 0x2A, 0x2A, 0x44, 0x44, 0x5F, 0x44, 0x44, 0x40, 0x51, 0x4A, 0x44,
    0x40, 0x40, 0x44, 0x4A, 0x51, 0x40, 0x00, 0x00, 0xFF, 0x01, 0x03, 0xE0,
    0x80, 0xFF, 0x00, 0x00, 0x08, 0x08, 0x6B, 0x6B, 0x08, 0x36, 0x12, 0x36,
    0x24, 0x36, 0x06, 0x0F, 0x09, 0x0F, 0x06, 0x00, 0x00, 0x18, 0x18, 0x00,
    0x00, 0x00, 0x10, 0x10, 0x00, 0x30, 0x40, 0xFF, 0x01, 0x01, 0x00, 0x1F,
    0x01, 0x01, 0x1E, 0x00, 0x19, 0x1D, 0x17, 0x12, 0x00, 0x3C, 0x3C, 0x3C,
    0x3C, 0x00, 0x00, 0x00, 0x00, 0x00 // #255 NBSP
};

// allow clean compilation with [-Wunused-const-variable=] and [-Wall]
static inline void avoid_unused_const_variable_compiler_warning(void) {
  (void)font;
}

#endif // FONT5X7_H


// ============================================================================
// ST7796_H7 — main display class
// ============================================================================
class ST7796_H7 {
public:
    int16_t _width  = 480;
    int16_t _height = 320;
    uint8_t _rotation = 1;
    uint8_t _font    = 2;
    uint16_t _fg = ST_WHITE, _bg = ST_BLACK;
    int16_t  _cx = 0, _cy = 0;

    void begin() {
        pinMode(ST_CS,  OUTPUT); digitalWrite(ST_CS,  HIGH);
        pinMode(ST_DC,  OUTPUT); digitalWrite(ST_DC,  HIGH);
        pinMode(ST_RST, OUTPUT);
        _st_cs_port = digitalPinToPort(ST_CS);  _st_cs_mask = digitalPinToBitMask(ST_CS);
        _st_dc_port = digitalPinToPort(ST_DC);  _st_dc_mask = digitalPinToBitMask(ST_DC);

        _st_spi_ptr = new SPIClass(ST_MOSI, ST_MISO, ST_SCK);
        _st_spi_ptr->begin();
        _st_spi_ptr->beginTransaction(SPISettings(ST_SPEED, MSBFIRST, SPI_MODE0));

        // Soften the display pins' edges (see ST_PIN_SPEED above). Must come
        // after begin()/beginTransaction(), which set the pins up.
        _st_set_pin_speed(ST_SCK,  ST_PIN_SPEED);
        _st_set_pin_speed(ST_MOSI, ST_PIN_SPEED);
        _st_set_pin_speed(ST_CS,   ST_PIN_SPEED);
        _st_set_pin_speed(ST_DC,   ST_PIN_SPEED);

        // Hardware reset
        digitalWrite(ST_RST, LOW);  delay(120);
        digitalWrite(ST_RST, HIGH); delay(120);

        // Init sequence
        _st_write_cmd(ST_SWRESET); delay(150);
        _st_write_cmd(ST_SLPOUT);  delay(120);
        _st_write_cmd_dat(ST_COLMOD, 0x55);  // 16-bit RGB565
        _st_write_cmd_dat(0xB2, 0x0C); _st_write_dat(0x0C);
        _st_write_dat(0x00); _st_write_dat(0x33); _st_write_dat(0x33);
        _st_write_cmd_dat(0xB7, 0x35);
        _st_write_cmd_dat(0xBB, 0x19);
        _st_write_cmd_dat(0xC0, 0x2C);
        _st_write_cmd_dat(0xC2, 0x01);
        _st_write_cmd_dat(0xC3, 0x12);
        _st_write_cmd_dat(0xC4, 0x20);
        _st_write_cmd_dat(0xC6, 0x0F);
        _st_write_cmd(0xD0); _st_write_dat(0xA4); _st_write_dat(0xA1);
        _st_write_cmd(ST_INVON);  // IPS panel requires inversion
        _st_write_cmd(ST_NORON);
        setRotation(_rotation);
        _st_write_cmd(ST_DISPON);
        delay(10);
    }

    void setRotation(uint8_t r) {
        _rotation = r & 3;
        uint8_t madctl = 0;
        switch (_rotation) {
            case 0: madctl = 0x48; _width = 320; _height = 480; break;
            case 1: madctl = 0x28; _width = 480; _height = 320; break;
            case 2: madctl = 0x88; _width = 320; _height = 480; break;
            case 3: madctl = 0xE8; _width = 480; _height = 320; break;
        }
        _st_write_cmd_dat(ST_MADCTL, madctl);
    }

    // Colour inversion on/off, same name and meaning as TFT_eSPI's
    // invertDisplay(). begin() turns inversion ON, which IPS panels need for true
    // colours; a standard (non-IPS) TFT version of the ST7796 needs it OFF instead.
    // Takes effect at once, no redraw needed.
    void invertDisplay(bool i) {
        _st_write_cmd(i ? ST_INVON : ST_INVOFF);
    }

    // ---- Window / pixel access ----------------------------------------------
    void setWindow(int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
        _st_write_cmd(ST_CASET);
        _st_dc_dat(); _st_cs_lo();
        _st_spi_ptr->transfer(x0 >> 8); _st_spi_ptr->transfer(x0);
        _st_spi_ptr->transfer(x1 >> 8); _st_spi_ptr->transfer(x1);
        _st_cs_hi();
        _st_write_cmd(ST_RASET);
        _st_dc_dat(); _st_cs_lo();
        _st_spi_ptr->transfer(y0 >> 8); _st_spi_ptr->transfer(y0);
        _st_spi_ptr->transfer(y1 >> 8); _st_spi_ptr->transfer(y1);
        _st_cs_hi();
        _st_write_cmd(ST_RAMWR);
    }

    void startWrite() {}  // compatibility stubs
    void endWrite()   {}

    // ---- Drawing primitives -------------------------------------------------
    void fillScreen(uint16_t colour) {
        setWindow(0, 0, _width - 1, _height - 1);
        _st_flood(colour, (uint32_t)_width * _height);
    }

    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t colour) {
        if (x >= _width || y >= _height || w <= 0 || h <= 0) return;
        if (x < 0) { w += x; x = 0; }
        if (y < 0) { h += y; y = 0; }
        if (x + w > _width)  w = _width  - x;
        if (y + h > _height) h = _height - y;
        setWindow(x, y, x + w - 1, y + h - 1);
        _st_flood(colour, (uint32_t)w * h);
    }

    void drawPixel(int32_t x, int32_t y, uint16_t colour) {
        if (x < 0 || x >= _width || y < 0 || y >= _height) return;
        setWindow(x, y, x, y);
        _st_dc_dat(); _st_cs_lo();
        _st_spi_ptr->transfer(colour >> 8);
        _st_spi_ptr->transfer(colour & 0xFF);
        _st_cs_hi();
    }

    void drawFastHLine(int32_t x, int32_t y, int32_t w, uint16_t colour) {
        fillRect(x, y, w, 1, colour);
    }
    void drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t colour) {
        fillRect(x, y, 1, h, colour);
    }

    void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t colour) {
        drawFastHLine(x, y, w, colour);
        drawFastHLine(x, y + h - 1, w, colour);
        drawFastVLine(x, y, h, colour);
        drawFastVLine(x + w - 1, y, h, colour);
    }

    void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t colour) {
        int16_t dx = abs(x1 - x0), dy = abs(y1 - y0);
        int16_t sx = (x0 < x1) ? 1 : -1, sy = (y0 < y1) ? 1 : -1;
        int16_t err = dx - dy;
        while (true) {
            drawPixel(x0, y0, colour);
            if (x0 == x1 && y0 == y1) break;
            int16_t e2 = 2 * err;
            if (e2 > -dy) { err -= dy; x0 += sx; }
            if (e2 <  dx) { err += dx; y0 += sy; }
        }
    }

    void drawCircle(int32_t x0, int32_t y0, int32_t r, uint16_t colour) {
        int32_t x = r, y = 0, err = 0;
        while (x >= y) {
            drawPixel(x0+x, y0+y, colour); drawPixel(x0+y, y0+x, colour);
            drawPixel(x0-y, y0+x, colour); drawPixel(x0-x, y0+y, colour);
            drawPixel(x0-x, y0-y, colour); drawPixel(x0-y, y0-x, colour);
            drawPixel(x0+y, y0-x, colour); drawPixel(x0+x, y0-y, colour);
            y++; err += 1 + 2*y;
            if (2*(err-x) + 1 > 0) { x--; err += 1 - 2*x; }
        }
    }

    // ---- Rounded rects (radius ignored — draws plain rect) -----------------
    void fillRoundRect(int32_t x,int32_t y,int32_t w,int32_t h,int32_t /*r*/,uint16_t c){
        fillRect(x,y,w,h,c);
    }
    void drawRoundRect(int32_t x,int32_t y,int32_t w,int32_t h,int32_t /*r*/,uint16_t c){
        drawRect(x,y,w,h,c);
    }

    // ---- print() overloads to remove ambiguity ------------------------------
    void print(char c)   { char s[2]={c,0}; print(s); }
    void print(int n)    { print((int32_t)n); }
    void print(uint16_t n){ print((uint32_t)n); }

    // ---- color565 alias (TFT_eSPI spelling) ---------------------------------
    uint16_t color565(uint8_t r,uint8_t g,uint8_t b){ return ((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3); }

    // ---- Image / sprite blit ------------------------------------------------
    void pushImage(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t* data) {
        if (x >= _width || y >= _height) return;
        setWindow(x, y, x + w - 1, y + h - 1);
        _st_blit(data, (uint32_t)w * h);
    }
    void pushImage(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t* data) {
        pushImage(x, y, w, h, (const uint16_t*)data);
    }
    // No byte swap — for bitmaps already in display byte order
    void pushImageRaw(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t* data) {
        if (x >= _width || y >= _height) return;
        setWindow(x, y, x + w - 1, y + h - 1);
        _st_blit_raw(data, (uint32_t)w * h);
    }

    // ---- Text ---------------------------------------------------------------
    void setTextFont(uint8_t f) { _font = f; }
    void setTextColor(uint16_t fg, uint16_t bg) { _fg = fg; _bg = bg; }
    void setTextColor(uint16_t fg) { _fg = fg; _bg = 0; }
    void setCursor(int16_t x, int16_t y) { _cx = x; _cy = y; }

    uint8_t fontW() { return (_font <= 1) ? 6 : (_font <= 2) ? 8 : 12; }
    uint8_t fontH() { return (_font <= 1) ? 8 : (_font <= 2) ? 16 : 24; }
    int16_t fontHeight(uint8_t f = 0) { uint8_t sf = _font; if(f) _font=f; int16_t h=fontH(); _font=sf; return h; }

    int16_t textWidth(const char* str) {
        return strlen(str) * fontW();
    }

    // Draw a single character using 5x7 GLCD font scaled to font size
    void drawChar(int16_t x, int16_t y, char c, uint16_t fg, uint16_t bg) {
        if ((uint8_t)c < 32) c = ' ';
        uint8_t scale = (_font <= 1) ? 1 : (_font <= 2) ? 2 : 3;
        uint8_t cw = 6;  // 5 data cols + 1 gap
        uint8_t ch = 8;
        uint16_t idx = (uint8_t)c * 5;
        // Build the character into a small pixel buffer and blit in one go
        uint8_t pw = cw * scale;
        uint8_t ph = ch * scale;
        // Use stack buffer for small chars (max 18*24 = 432 pixels)
        uint16_t buf[18 * 24];
        for (uint8_t col = 0; col < cw; col++) {
            uint8_t bits = (col < 5) ? font[idx + col] : 0;
            for (uint8_t row = 0; row < ch; row++) {
                uint16_t colour = (bits & (1 << row)) ? fg : bg;
                for (uint8_t sr = 0; sr < scale; sr++) {
                    for (uint8_t sc = 0; sc < scale; sc++) {
                        int16_t px = col * scale + sc;
                        int16_t py = row * scale + sr;
                        buf[py * pw + px] = colour;
                    }
                }
            }
        }
        // Single blit for the whole character
        setWindow(x, y, x + pw - 1, y + ph - 1);
        _st_blit(buf, (uint32_t)pw * ph);
    }

    void print(const char* str) {
        while (*str) {
            if (*str == '\n') { _cy += fontH(); _cx = 0; str++; continue; }
            drawChar(_cx, _cy, *str, _fg, _bg);
            _cx += fontW();
            str++;
        }
    }
    void print(const String& s) { print(s.c_str()); }
    void println(const char* str) { print(str); _cy += fontH(); _cx = 0; }
    void println(const String& s) { println(s.c_str()); }
    void print(int32_t n)  { print(String(n)); }
    void print(uint32_t n) { print(String(n)); }
    void print(float f, int dec = 2) { print(String(f, dec)); }

    void drawString(const char* str, int16_t x, int16_t y) {
        setCursor(x, y); print(str);
    }
    void drawString(const String& s, int16_t x, int16_t y) {
        drawString(s.c_str(), x, y);
    }

    // drawNumber — TFT_eSPI compatibility
    void drawNumber(long n, int16_t x, int16_t y) {
        drawString(String(n), x, y);
    }
};

// ============================================================================
// ST7796_Sprite — off-screen buffer with pushSprite()
// Matches the commonly used parts of the TFT_eSprite API
// ============================================================================
class ST7796_Sprite {
public:
    ST7796_H7* _tft;
    uint16_t*  _buf = nullptr;
    int16_t    _w = 0, _h = 0;
    uint16_t   _fg = ST_WHITE, _bg = ST_BLACK;
    int16_t    _cx = 0, _cy = 0;
    uint8_t    _font = 2;

    ST7796_Sprite() : _tft(nullptr) {}
    ST7796_Sprite(ST7796_H7* tft) : _tft(tft) {}

    void createSprite(int16_t w, int16_t h) {
        deleteSprite();
        _w = w; _h = h;
        _buf = (uint16_t*)malloc(w * h * 2);
        if (_buf) memset(_buf, 0, w * h * 2);
    }
    void deleteSprite() {
        if (_buf) { free(_buf); _buf = nullptr; }
        _w = _h = 0;
    }

    void fillSprite(uint16_t colour) {
        if (!_buf) return;
        uint32_t n = (uint32_t)_w * _h;
        for (uint32_t i = 0; i < n; i++) _buf[i] = colour;
    }

    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t colour) {
        if (!_buf) return;
        for (int16_t row = y; row < y + h; row++) {
            if (row < 0 || row >= _h) continue;
            for (int16_t col = x; col < x + w; col++) {
                if (col < 0 || col >= _w) continue;
                _buf[row * _w + col] = colour;
            }
        }
    }

    void drawPixel(int16_t x, int16_t y, uint16_t colour) {
        if (!_buf || x < 0 || x >= _w || y < 0 || y >= _h) return;
        _buf[y * _w + x] = colour;
    }

    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t colour) {
        int16_t dx = abs(x1-x0), dy = abs(y1-y0);
        int16_t sx = x0<x1?1:-1, sy = y0<y1?1:-1, err = dx-dy;
        while(true) {
            drawPixel(x0, y0, colour);
            if(x0==x1&&y0==y1) break;
            int16_t e2=2*err;
            if(e2>-dy){err-=dy;x0+=sx;}
            if(e2< dx){err+=dx;y0+=sy;}
        }
    }

    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t colour) {
        for (int16_t i = x; i < x+w; i++) { drawPixel(i, y, colour); drawPixel(i, y+h-1, colour); }
        for (int16_t i = y; i < y+h; i++) { drawPixel(x, i, colour); drawPixel(x+w-1, i, colour); }
    }

    void drawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t colour) {
        int16_t x=r, y=0, err=0;
        while(x>=y) {
            drawPixel(x0+x,y0+y,colour); drawPixel(x0+y,y0+x,colour);
            drawPixel(x0-y,y0+x,colour); drawPixel(x0-x,y0+y,colour);
            drawPixel(x0-x,y0-y,colour); drawPixel(x0-y,y0-x,colour);
            drawPixel(x0+y,y0-x,colour); drawPixel(x0+x,y0-y,colour);
            y++; err+=1+2*y;
            if(2*(err-x)+1>0){x--;err+=1-2*x;}
        }
    }

    void fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t colour) {
        for (int16_t y = -r; y <= r; y++) {
            int16_t x = (int16_t)sqrt((float)(r*r - y*y));
            fillRect(x0 - x, y0 + y, 2*x+1, 1, colour);
        }
    }

    void fillTriangle(int16_t x0,int16_t y0,int16_t x1,int16_t y1,int16_t x2,int16_t y2,uint16_t c){
        if(y0>y1){int16_t t;t=y0;y0=y1;y1=t;t=x0;x0=x1;x1=t;}
        if(y1>y2){int16_t t;t=y1;y1=y2;y2=t;t=x1;x1=x2;x2=t;}
        if(y0>y1){int16_t t;t=y0;y0=y1;y1=t;t=x0;x0=x1;x1=t;}
        if(y0==y2) return;
        for(int16_t y=y0;y<=y2;y++){
            int16_t ax,bx;
            if(y<y1){
                ax=x0+(int16_t)((long)(x1-x0)*(y-y0)/(y1-y0==0?1:y1-y0));
                bx=x0+(int16_t)((long)(x2-x0)*(y-y0)/(y2-y0==0?1:y2-y0));
            } else {
                ax=x1+(int16_t)((long)(x2-x1)*(y-y1)/(y2-y1==0?1:y2-y1));
                bx=x0+(int16_t)((long)(x2-x0)*(y-y0)/(y2-y0==0?1:y2-y0));
            }
            if(ax>bx){int16_t t=ax;ax=bx;bx=t;}
            fillRect(ax,y,bx-ax+1,1,c);
        }
    }

    void setTextFont(uint8_t f) { _font = f; }
    void setTextColor(uint16_t fg, uint16_t bg) { _fg = fg; _bg = bg; }
    void setTextColor(uint16_t fg) { _fg = fg; }
    void setCursor(int16_t x, int16_t y) { _cx = x; _cy = y; }

    uint8_t fontW() { return (_font <= 1) ? 6 : (_font <= 2) ? 8 : 12; }
    uint8_t fontH() { return (_font <= 1) ? 8 : (_font <= 2) ? 16 : 24; }
    int16_t fontHeight(uint8_t /*f*/ = 0) { return fontH(); }
    int16_t textWidth(const char* s) { return strlen(s) * fontW(); }

    void drawChar(int16_t x, int16_t y, char c, uint16_t fg, uint16_t bg) {
        if ((uint8_t)c < 32) c = ' ';
        uint8_t scale = (_font <= 1) ? 1 : (_font <= 2) ? 2 : 3;
        uint8_t cw = 6;
        uint8_t ch = 8;
        uint16_t idx = (uint8_t)c * 5;
        for (uint8_t col = 0; col < cw; col++) {
            uint8_t bits = (col < 5) ? font[idx + col] : 0;
            for (uint8_t row = 0; row < ch; row++) {
                uint16_t colour = (bits & (1 << row)) ? fg : bg;
                for (uint8_t sr = 0; sr < scale; sr++)
                    for (uint8_t sc = 0; sc < scale; sc++)
                        drawPixel(x + col*scale + sc, y + row*scale + sr, colour);
            }
        }
    }

    void print(const char* str) {
        while (*str) {
            if (*str == '\n') { _cy += fontH(); _cx = 0; str++; continue; }
            drawChar(_cx, _cy, *str, _fg, _bg);
            _cx += fontW(); str++;
        }
    }
    void print(const String& s) { print(s.c_str()); }
    void println(const char* s) { print(s); _cy += fontH(); _cx = 0; }
    void println(const String& s) { println(s.c_str()); }
    void print(int32_t n)  { print(String(n)); }
    void print(uint32_t n) { print(String(n)); }
    void print(float f, int d=2) { print(String(f,d)); }

    void drawString(const char* s, int16_t x, int16_t y) { setCursor(x,y); print(s); }
    void drawString(const String& s, int16_t x, int16_t y) { drawString(s.c_str(),x,y); }
    void drawNumber(long n, int16_t x, int16_t y) { drawString(String(n),x,y); }

    // Load image data into sprite buffer
    void pushImage(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t* data) {
        for(int16_t row=0; row<h; row++) {
            if(y+row<0 || y+row>=_h) continue;
            for(int16_t col=0; col<w; col++) {
                if(x+col>=0 && x+col<_w)
                    _buf[(y+row)*_w+(x+col)] = data[row*w+col];
            }
        }
    }
    void pushImage(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t* data) {
        pushImage(x, y, w, h, (const uint16_t*)data);
    }

    // Push sprite to display
    void pushSprite(int16_t x, int16_t y) {
        if (!_buf || !_tft) return;
        _tft->pushImage(x, y, _w, _h, _buf);
    }
};

// ---- Colour helper ----------------------------------------------------------
static inline uint16_t colour565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
static inline uint16_t toRGB565(uint16_t c) { return c; }

#endif // ST7796_H7_H
