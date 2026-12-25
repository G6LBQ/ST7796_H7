# ST7796_H7

A fast, lightweight driver for 3.5" 480 × 320 **ST7796S** SPI displays on the **STM32H7**, written for the [Irwell HF transceiver](https://g6lbq.blogspot.com/p/the-irwell-hf-transceiver-project-index.html) by Andy Hunter G6LBQ.

It covers the parts of the TFT_eSPI API most sketches use, so code written for TFT_eSPI needs only small changes. It also includes a renderer for [U8g2](https://github.com/olikraus/u8g2) fonts, so you get smooth proportional text without TFT_eSPI or U8g2_for_TFT_eSPI.

## Features

- Rectangles, lines, circles, pixels and solid fills, sent to the panel through a buffered SPI path
- RGB565 images (`pushImage`), with or without byte swapping
- Off-screen sprites (`ST7796_Sprite`) for flicker-free redraws
- A built-in 5×7 font, drawn at three sizes
- U8g2 fonts through `U8g2_H7`: any of the hundreds of U8g2 fonts, with UTF-8 text and width measurement
- Four rotations, plus colour inversion on or off for IPS and non-IPS panels
- Adjustable pin edge speed to cut SPI hash in a nearby receiver

## Requirements

- An **STM32H7** board, using the [STM32duino core](https://github.com/stm32duino/Arduino_Core_STM32) (STMicroelectronics in the Boards Manager). Developed on the **WeAct MiniSTM32H723VGT6**.
- The **U8g2** library by olikraus. Install it from the Library Manager: search for "U8g2". It's needed even if you only use the built-in font.

The driver uses STM32 GPIO registers directly for speed, so it won't run on other chip families as it stands.

## Installing

1. Download this repository as a ZIP (**Code → Download ZIP**), or grab a release.
2. In the Arduino IDE: **Sketch → Include Library → Add .ZIP Library...** and pick the ZIP.
3. Install **U8g2** from the Library Manager if you don't have it.
4. Try **File → Examples → ST7796_H7 → HelloWorld**.

## Wiring

Default pins (WeAct MiniSTM32H723VGT6, SPI4):

| Display | STM32 pin |
|---|---|
| SCK | PE12 |
| MOSI (SDA) | PE14 |
| MISO (SDO) | PE13 |
| CS | PC5 |
| DC (RS) | PB1 |
| RESET | PB0 |

The backlight (LED/BL) isn't driven by the library. Connect it to 3.3 V, or to a pin of your own if you want to switch or dim it.

### Using other pins

Edit the `ST_xxx` defines near the top of `src/ST7796_H7.h`. SCK, MOSI and MISO must be pins that form a hardware SPI bus on your chip. CS, DC and RESET can be any GPIO pins. Everything else follows the defines automatically.

Other settings in the same place:

- `ST_SPEED`: SPI clock, 40 MHz by default
- `ST_PIN_SPEED`: edge speed of the SCK, MOSI, CS and DC pins, from 0 (slowest) to 3 (fastest). The default of 1 keeps the edges gentle, which reduces HF birdies in a radio. If you see garbled pixels, raise it by one step or lower `ST_SPEED`.

## Quick start

```cpp
#include <ST7796_H7.h>

ST7796_H7 tft;

void setup() {
  tft.begin();
  tft.setRotation(1);               // landscape, 480 x 320
  tft.fillScreen(ST_BLACK);
  tft.fillRect(20, 20, 200, 100, ST_BLUE);
  tft.setTextFont(4);
  tft.setTextColor(ST_WHITE, ST_BLACK);
  tft.drawString("Hello", 20, 150);
}

void loop() {}
```

### U8g2 fonts

```cpp
#include <ST7796_H7.h>
#include <U8g2_H7.h>

ST7796_H7 tft;
U8g2_H7   u8f;

void setup() {
  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(ST_BLACK);

  u8f.begin(tft);
  u8f.setFontMode(1);                // 1 = transparent background
  u8f.setForegroundColor(ST_YELLOW);
  u8f.setFont(u8g2_font_fub42_tf);
  u8f.setCursor(20, 100);            // y is the text baseline
  u8f.print("14.074.000");
}

void loop() {}
```

## Using other fonts

`U8g2_H7.h` declares eight fonts ready to use: `u8g2_font_helvB12_tf`, `helvB14_tf`, `logisoso16_tf`, `logisoso20_tf`, `logisoso32_tf`, `logisoso42_tf`, `fub35_tf` and `fub42_tf`.

To use any other U8g2 font, declare it once in your sketch and then use it as normal:

```cpp
extern const uint8_t u8g2_font_ncenB18_tr[];
...
u8f.setFont(u8g2_font_ncenB18_tr);
```

Browse the fonts in the [U8g2 font list](https://github.com/olikraus/u8g2/wiki/fntlistall). Only fonts you actually use take up flash.

Don't include `<U8g2lib.h>` in the same file as `U8g2_H7.h`: the two define some of the same names. The library includes it for you, in its own file.

## Main functions

**Display (`ST7796_H7`)**

| Function | Notes |
|---|---|
| `begin()` | Sets up SPI and the panel |
| `setRotation(r)` | 0–3. 1 and 3 are landscape |
| `invertDisplay(on)` | On by default, which IPS panels need for true colours. Turn it off for non-IPS panels |
| `fillScreen(c)`, `fillRect(x, y, w, h, c)` | Solid fills |
| `drawRect`, `drawLine`, `drawFastHLine`, `drawFastVLine`, `drawPixel`, `drawCircle` | Outlines and pixels |
| `fillRoundRect`, `drawRoundRect` | Provided for TFT_eSPI compatibility. The radius is ignored, so they draw square corners |
| `pushImage(x, y, w, h, data)` | RGB565 image, byte-swapped as it's sent |
| `pushImageRaw(x, y, w, h, data)` | RGB565 image already in display byte order |
| `setTextFont(f)`, `setTextColor(fg, bg)`, `setCursor`, `print`, `println`, `drawString`, `drawNumber`, `textWidth` | Built-in font: 1 = small (8 px), 2 = medium (16 px), 4 = large (24 px) |
| `color565(r, g, b)` | Converts 8-bit RGB to RGB565 |

**Sprites (`ST7796_Sprite`)**

```cpp
ST7796_Sprite spr(&tft);
spr.createSprite(200, 60);   // needs w x h x 2 bytes of RAM
spr.fillSprite(ST_BLACK);
spr.fillCircle(30, 30, 20, ST_RED);
spr.pushSprite(10, 10);
```

Sprites also have `fillRect`, `drawLine`, `drawPixel`, `drawCircle`, `fillTriangle`, text and `pushImage`.

**U8g2 fonts (`U8g2_H7`)**

`begin(tft)`, `setFont`, `setFontMode`, `setFontDirection`, `setForegroundColor`, `setBackgroundColor`, `setCursor`, `print`, `drawStr`, `drawGlyph`, `getUTF8Width`, `getFontAscent`, `getFontDescent`

## Colours

`ST_BLACK`, `ST_WHITE`, `ST_RED`, `ST_GREEN`, `ST_BLUE`, `ST_CYAN`, `ST_MAGENTA`, `ST_YELLOW`, `ST_ORANGE`. The TFT_eSPI names (`TFT_BLACK`, `TFT_NAVY`, `TFT_DARKGREY` and so on) also work.

## Licence

MIT, see [LICENSE](LICENSE). The built-in font comes from Adafruit GFX, and the U8g2 renderer is adapted from U8g2_for_TFT_eSPI and U8g2_for_Adafruit_GFX. Both are under BSD licences: see [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).

## More

The Irwell transceiver and other homebrew projects are written up on my blog: [g6lbq.blogspot.com](https://g6lbq.blogspot.com/)

73 de Andy G6LBQ
