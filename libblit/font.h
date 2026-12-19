#ifndef __FONT_H
#define __FONT_H

#include <stdint.h>
#include "blit.h"


typedef enum {
    FONT_FIXED_WIDTH = 0x01,
    FONT_PACKED = 0x02,
} FONT__KIND;

typedef struct _Font
{
  const uint32_t *bitmap;
  uint16_t kind;
} Font;

typedef struct _FixedWidthFont
{
  const uint32_t *bitmap;
  uint16_t kind;
  uint16_t width;
  uint16_t height;
  uint16_t words_per_line;
} FixedWidthFont;

typedef struct _PackedFontChar
{
  uint16_t id;
  uint16_t x;
  uint16_t y;
  uint16_t width;
  uint16_t height;
  int16_t xoffset;
  int16_t yoffset;
  int16_t xadvance;
} PackedFontChar;

typedef struct _PackedFontKerning
{
  uint16_t first;
  uint16_t second;
  int16_t amount;
} PackedFontKerning;


typedef struct _PackedFont
{
  const uint32_t *bitmap;
  uint16_t kind;
  uint16_t words_per_line;
  uint16_t height;
  uint16_t base;
  uint16_t line_height;
  uint16_t char_count;
  uint16_t kerning_count;
  const PackedFontChar *chars;
  const PackedFontKerning *kernings;
} PackedFont;

//extern FixedWidthFont Font_24_32;
extern FixedWidthFont Font_24_16_Console;
extern PackedFont Arial_128;

void fb_draw_string(
        FrameBufferDef *FB,
        uint16_t x, uint16_t y,
        Font* font, const char * str,
        uint16_t foreground_colour,
        uint16_t background_colour
    );

uint16_t get_line_width(Font* font, const char * str);
uint16_t get_line_height(Font* font);

#endif
