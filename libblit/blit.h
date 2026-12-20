#ifndef __BLIT_H
#define __BLIT_H

#include "hdmi_defs.h"

#define FB_WORD_SIZE 32

#define Colour_BLACK 0x0


#define Colour_RED 0x1
#define Colour_GREEN 0x2
#define Colour_YELLOW 0x3
#define Colour_BLUE 0x4
#define Colour_MAGENTA 0x5
#define Colour_CIAN 0x6
#define Colour_WHITE 0x7
#define Colour_TRANSPARENT 0x8

/**
 * Image attributes
**/

typedef struct {
    uint32_t d1;
    uint32_t d2;
    uint32_t d3;
    uint32_t d4;
    uint32_t d5;
    uint32_t d6;
    uint32_t d7;
    uint32_t d8;
    uint32_t d9;
    uint32_t d10;
    uint32_t d11;
    uint32_t d12;
} FBDebug;

 typedef struct {
    uint32_t *bp[6];
    uint16_t words_per_line;
    uint16_t lines;
    uint16_t current_colour;
    uint16_t bit_planes;
    uint32_t plane_size_bytes;
    FBDebug da;
    FBDebug db;
} FrameBufferDef;

extern FrameBufferDef FB;

void fb_setup(FrameBufferDef *fb_def, uint32_t *fb, uint16_t width, uint16_t height, uint16_t current_colour, uint16_t bit_planes);
void fb_setup_screen(FrameBufferDef *fb_def, screen_definition screen, uint16_t current_colour);

void fb_clear(FrameBufferDef *fb_def, uint16_t colour);

#define BLIT_OP_NORMAL 0
#define BLIT_OP_OR 1
#define BLIT_OP_AND 2
#define BLIT_OP_EOR 3
#define BLIT_OP_NOT_OR 4
#define BLIT_OP_NOT_AND 5
#define BLIT_OP_NOT_EOR 6

void fb_blit(
    uint16_t dx, uint16_t dy,
    uint16_t d_words_per_line,
    uint32_t *d_fb,
    uint16_t sx, uint16_t sy,
    uint16_t sw, uint16_t sh,
    uint16_t s_words_per_line,
    const uint32_t *s_fb,
    uint16_t operation);

void fb_blit_colour(
    FrameBufferDef *fb_def,
    uint16_t x, uint16_t y,
    uint16_t sx, uint16_t sy,
    uint16_t sw, uint16_t sh,
    uint16_t s_words_per_line,
    const uint32_t *sprite,
    uint16_t foreground_colour,
    uint16_t background_colour);

void fb_blit_transparent(
    FrameBufferDef *fb_def,
    uint16_t x, uint16_t y,
    uint16_t sx, uint16_t sy,
    uint16_t sw, uint16_t sh,
    uint16_t s_words_per_line,
    const uint32_t *sprite,
    uint16_t foreground_colour);

void fb_draw_rectangle(
    FrameBufferDef *fb_def,
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    uint16_t colour);


// void fb_blit_colour_a(
//     uint16_t x, uint16_t y,
//     uint16_t sx, uint16_t sy,
//     uint16_t sw, uint16_t sh,
//     uint16_t s_words_per_line,
//     const uint32_t *sprite,
//     uint16_t foreground_colour,
//     uint16_t background_colour);
//
// void fb_blit_transparent_a(
//     uint16_t x, uint16_t y,
//     uint16_t sx, uint16_t sy,
//     uint16_t sw, uint16_t sh,
//     uint16_t s_words_per_line,
//     const uint32_t *sprite,
//     uint16_t foreground_colour);

void fb_draw_rectangle_a(
    FrameBufferDef *fb_def,
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    uint16_t colour);

void fb_clear_point(
    FrameBufferDef *fb_def,
    uint16_t x, uint16_t y);

void fb_draw_point(
    FrameBufferDef *fb_def,
    uint16_t x, uint16_t y,
    uint16_t colour);

#endif
