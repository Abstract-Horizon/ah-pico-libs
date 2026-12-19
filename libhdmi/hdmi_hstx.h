#ifndef __HDMI_HSTX_H
#define __HDMI_HSTX_H

// #include "video_definition.h"
#include "hdmi_defs.h"


void hstx_hdmi_init(hdmi_definition* hdmi_def);

extern volatile uint16_t v_scanline;
extern volatile uint32_t video_frame_count;

extern uint16_t *scan_line_double_buffer[2];

// Method written in assembler to convert three bit plates to
// values from palettel pointer.
// TODO currently this method expects all three bit planes to be one after another:
// introduce a structure with each bit plane's pointer along with ability to define how many bit planes are there
void encode_4bp(
    uint16_t *line_buf,
    screen_definition *screen,
    uint32_t offset_in_32_bit_words,
    uint16_t bit_offset);

void encode_3bp(
    uint16_t *line_buf,
    screen_definition *screen,
    uint32_t offset_in_32_bit_words,
    uint16_t bit_offset);

void encode_2bp(
    uint16_t *line_buf,
    screen_definition *screen,
    uint32_t offset_in_32_bit_words,
    uint16_t bit_offset);

void encode_sprite_3bp(
    uint16_t *line_buf,
    uint32_t *sprite_line,
    uint16_t *palette);

#endif
