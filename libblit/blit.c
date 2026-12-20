#include "blit.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h> //memset()
#include <math.h>

#define COLOUR_BIT_MASK  0x01

#define DEBUG_LINE 6

FrameBufferDef FB;

/******************************************************************************
function: Create Image
parameter:
    image   :   Pointer to the image cache
    width   :   The width of the picture
    Height  :   The height of the picture
    Color   :   Whether the picture is inverted
******************************************************************************/
void fb_setup(FrameBufferDef *fb_def, uint32_t *fb, uint16_t width, uint16_t height, uint16_t current_colour, uint16_t bit_planes) {
    fb_def->words_per_line = width / FB_WORD_SIZE;
    fb_def->bit_planes = bit_planes;
    fb_def->lines = height;
    fb_def->current_colour = current_colour;
    fb_def->plane_size_bytes = fb_def->words_per_line * fb_def->lines;

    fb_def->bp[0] = fb;
    fb_def->bp[1] = bit_planes >= 2 ? (fb_def->bp[0] + fb_def->plane_size_bytes) : 0;
    fb_def->bp[2] = bit_planes >= 3 ? (fb_def->bp[1] + fb_def->plane_size_bytes) : 0;
    fb_def->bp[3] = bit_planes >= 4 ? (fb_def->bp[2] + fb_def->plane_size_bytes) : 0;
    fb_def->bp[4] = bit_planes >= 5 ? (fb_def->bp[3] + fb_def->plane_size_bytes) : 0;
    fb_def->bp[5] = bit_planes >= 6 ? (fb_def->bp[4] + FB.plane_size_bytes) : 0;

}

void fb_setup_screen(FrameBufferDef *fb_def, screen_definition screen, uint16_t current_colour) {
    fb_def->words_per_line = screen.fb_width / FB_WORD_SIZE;
    fb_def->bit_planes = screen.bitplanes;
    fb_def->lines = screen.fb_height;
    fb_def->current_colour = current_colour;
    fb_def->plane_size_bytes = fb_def->words_per_line * fb_def->lines;

    fb_def->bp[0] = screen.bp0;
    fb_def->bp[1] = screen.bp1;
    fb_def->bp[2] = screen.bp2;
    fb_def->bp[3] = screen.bp3;
    fb_def->bp[4] = screen.bp4;
    fb_def->bp[5] = screen.bp5;
}

void fb_clear(FrameBufferDef *fb_def, uint16_t colour) {
    uint16_t width_in_words = fb_def->words_per_line;
    uint32_t ptr = 0;
    uint32_t fill = 0;
    uint16_t c = colour;

    // printf("fb_clear: fb_def->bit_planes=%d, fb_def->bp[0]=%lx, fb_def->bp[1]=%lx, fb_def->bp[2]=%lx\n", fb_def->bit_planes, (uint32_t)fb_def->bp[0], (uint32_t)fb_def->bp[1], (uint32_t)fb_def->bp[2]);
    for (uint16_t bp = 0; bp < fb_def->bit_planes; bp++) {
        uint32_t *fb = fb_def->bp[bp];
        ptr = 0;
        fill = ((c & 0x01) == 0x01) ? 0xffffffff : 0x0;
        c = c >> 1;
        for (uint16_t y = 0; y < fb_def->lines; y++) {
            for (uint16_t x = 0; x < width_in_words; x++) {
                fb[ptr++] = fill;
            }
        }
    }
}

#define CASE_WHOLE_WORD 0
#define CASE_ONE_WORD 1
#define CASE_ALL 2


typedef struct {
    uint32_t c0; // Constant term (D=0, S=0)
    uint32_t c1; // D term
    uint32_t c2; // S term
    uint32_t c3; // D & S term
} BlitOp;

static const BlitOp OP_TABLE[] = {
    //                      c0          c1          c2          c3
    [BLIT_OP_NORMAL]  = { 0x00000000, 0x00000000, 0xFFFFFFFF, 0x00000000 }, // S
    [BLIT_OP_OR]      = { 0x00000000, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF }, // D ^ S ^ (D & S) = D | S
    [BLIT_OP_AND]     = { 0x00000000, 0x00000000, 0x00000000, 0xFFFFFFFF }, // D & S
    [BLIT_OP_EOR]     = { 0x00000000, 0xFFFFFFFF, 0xFFFFFFFF, 0x00000000 }, // D ^ S
    [BLIT_OP_NOT_OR]  = { 0xFFFFFFFF, 0x00000000, 0xFFFFFFFF, 0xFFFFFFFF }, // ~0 ^ S ^ (D & S)
    [BLIT_OP_NOT_AND] = { 0x00000000, 0xFFFFFFFF, 0x00000000, 0xFFFFFFFF }, // D ^ (D & S)
    [BLIT_OP_NOT_EOR] = { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x00000000 }, // ~0 ^ D ^ S
};  // d = m.c0 ^ (d & m.c1) ^ (s & m.c2) ^ (d & s & m.c3)

void fb_blit(
    uint16_t dx, uint16_t dy,
    uint16_t d_words_per_line,
    uint32_t *d_fb,
    uint16_t sx, uint16_t sy,
    uint16_t sw, uint16_t sh,
    uint16_t s_words_per_line,
    const uint32_t *s_fb,
    uint16_t operation) {

    uint16_t s_ptr = sy * s_words_per_line + sx / FB_WORD_SIZE;
    uint16_t s_bit = sx % FB_WORD_SIZE;

    uint16_t fb_ptr = dy * d_words_per_line + dx / FB_WORD_SIZE;
    uint16_t fb_bit = dx % FB_WORD_SIZE;

    uint16_t fb_last_bit = (dx + sw) % FB_WORD_SIZE;

    uint32_t first_fb_mask = ((1 << (fb_bit)) - 1);
    uint32_t first_fb_mask_not = ~first_fb_mask;

    uint32_t last_fb_mask_not = ((1 << fb_last_bit) - 1);
    uint32_t last_fb_mask = ~ last_fb_mask_not;

    if (fb_bit + sw == FB_WORD_SIZE) {
        last_fb_mask = first_fb_mask;
        last_fb_mask_not = first_fb_mask_not;
    } else if (fb_bit == 0 && sw < FB_WORD_SIZE) {
        first_fb_mask = last_fb_mask;
        first_fb_mask_not = last_fb_mask_not;
    }

    uint16_t adjust_right;
    uint16_t adjust_left;
    uint32_t blit_mask;
    uint32_t blit_mask_not;
    uint32_t blit_byte;
    uint32_t blit_byte_next;
    uint32_t sprite_byte;

    uint8_t shift_right = s_bit >= fb_bit;
    if (shift_right) {
        adjust_right = s_bit - fb_bit;
        adjust_left = FB_WORD_SIZE - adjust_right;
        blit_mask_not = ((1 << adjust_left) - 1);
    } else {
        adjust_left = fb_bit - s_bit;
        adjust_right = FB_WORD_SIZE - adjust_left;
        blit_mask_not = ((1 << adjust_left) - 1);
    }
    blit_mask = ~ blit_mask_not;

    uint32_t fb_bp_ptr = fb_ptr;
    uint32_t s_bp_ptr = s_ptr;

    fb_ptr = fb_bp_ptr;
    s_ptr = s_bp_ptr;

    int op_case;
    if (fb_bit == 0 && s_bit == 0 && sw == FB_WORD_SIZE) {  // One word only
        op_case = CASE_WHOLE_WORD;
    } else if (fb_bit + sw < FB_WORD_SIZE) {
        op_case = CASE_ONE_WORD;
    } else {
        op_case = CASE_ALL;
    }

    uint32_t d;

    for (uint16_t i = 0; i < sh; i++) {
        uint16_t remaining_bits = sw;
        uint32_t fb_start_ptr = fb_ptr;
        uint32_t s_start_ptr = s_ptr;

        const BlitOp m = OP_TABLE[operation];
        switch (op_case) {
            case CASE_WHOLE_WORD:
                // d_fb[fb_ptr] = s_fb[s_ptr];
                d_fb[fb_ptr] = m.c0 ^ (d_fb[fb_ptr] & m.c1) ^ (s_fb[s_ptr] & m.c2) ^ (d_fb[fb_ptr] & s_fb[s_ptr] & m.c3);
                break;
            case CASE_ONE_WORD:
                if (shift_right) {
                    blit_byte = s_fb[s_ptr] >> adjust_right;
                    s_ptr++;
                    sprite_byte = s_fb[s_ptr];
                    blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;

                    blit_byte = blit_byte | (blit_byte_next & blit_mask);
                } else {
                    blit_byte = s_fb[s_ptr] << adjust_left;
                }

                // d_fb[fb_ptr] = (d_fb[fb_ptr] & (first_fb_mask | last_fb_mask)) | (blit_byte & (first_fb_mask_not & last_fb_mask_not));
                d = d_fb[fb_ptr]; //  & (first_fb_mask | last_fb_mask));
                blit_byte =  m.c0 ^ (d & m.c1) ^ (blit_byte & m.c2) ^ (d & blit_byte & m.c3);
                d_fb[fb_ptr] = (d & (first_fb_mask | last_fb_mask)) | (blit_byte & (first_fb_mask_not & last_fb_mask_not));

                break;
            default:
                if (shift_right) {
                    blit_byte = s_fb[s_ptr] >> adjust_right;
                    s_ptr++;
                    sprite_byte = s_fb[s_ptr];
                    s_ptr++;

                    // rotate right for adjust_right
                    blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;
                    blit_byte = blit_byte | (blit_byte_next & blit_mask);
                } else {
                    sprite_byte = s_fb[s_ptr];
                    s_ptr++;

                    blit_byte = sprite_byte << adjust_left;
                    blit_byte_next = sprite_byte >> adjust_right;
                }

                // d_fb[fb_ptr] = (d_fb[fb_ptr] & first_fb_mask) | (blit_byte & first_fb_mask_not);
                d = d_fb[fb_ptr];
                blit_byte = m.c0 ^ (d & m.c1) ^ (blit_byte & m.c2) ^ (d & blit_byte & m.c3);
                d_fb[fb_ptr] = (d & first_fb_mask) | (blit_byte & first_fb_mask_not);
                fb_ptr++;

                remaining_bits -= FB_WORD_SIZE - fb_bit;

                while (remaining_bits >= FB_WORD_SIZE) {
                    blit_byte = blit_byte_next & blit_mask_not;

                    sprite_byte = s_fb[s_ptr];
                    s_ptr++;

                    // rotate right for adjust_right
                    blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;

                    blit_byte = blit_byte | (blit_byte_next & blit_mask);

                    // d_fb[fb_ptr++] = blit_byte;
                    d_fb[fb_ptr] = m.c0 ^ (d_fb[fb_ptr] & m.c1) ^ (blit_byte & m.c2) ^ (d_fb[fb_ptr] & blit_byte & m.c3);
                    fb_ptr++;
                    remaining_bits -= FB_WORD_SIZE;
                }

                if (remaining_bits > 0) {
                    blit_byte = blit_byte_next & blit_mask_not;

                    // Add condition here!
                    sprite_byte = s_fb[s_ptr];

                    // rotate right for adjust_right
                    blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;
                    blit_byte = blit_byte | (blit_byte_next & blit_mask);

                    // d_fb[fb_ptr] = (d_fb[fb_ptr] & last_fb_mask) | (blit_byte & last_fb_mask_not);
                    d = d_fb[fb_ptr];
                    blit_byte = m.c0 ^ (d & m.c1) ^ (blit_byte & m.c2) ^ (d & blit_byte & m.c3);
                    d_fb[fb_ptr] = (d & last_fb_mask) | (blit_byte & last_fb_mask_not);
                }
        }
        fb_ptr = fb_start_ptr + d_words_per_line;
        s_ptr = s_start_ptr + s_words_per_line;
    }
}


void fb_blit_colour(
    FrameBufferDef *fb_def,
    uint16_t x, uint16_t y,
    uint16_t sx, uint16_t sy,
    uint16_t sw, uint16_t sh,
    uint16_t s_words_per_line,
    const uint32_t *sprite,
    uint16_t foreground_colour,
    uint16_t background_colour) {

    uint16_t s_ptr = sy * s_words_per_line + sx / FB_WORD_SIZE;
    uint16_t s_bit = sx % FB_WORD_SIZE;

    uint16_t fb_ptr = y * fb_def->words_per_line + x / FB_WORD_SIZE;
    uint16_t fb_bit = x % FB_WORD_SIZE;

    uint16_t fb_last_bit = (x + sw) % FB_WORD_SIZE;

    uint32_t first_fb_mask = ((1 << (fb_bit)) - 1);
    uint32_t first_fb_mask_not = ~first_fb_mask;

    uint32_t last_fb_mask_not = ((1 << fb_last_bit) - 1);
    uint32_t last_fb_mask = ~ last_fb_mask_not;

    if (fb_bit + sw == FB_WORD_SIZE) {
        last_fb_mask = first_fb_mask;
        last_fb_mask_not = first_fb_mask_not;
    } else if (fb_bit == 0 && sw < FB_WORD_SIZE) {
        first_fb_mask = last_fb_mask;
        first_fb_mask_not = last_fb_mask_not;
    }

    uint16_t adjust_right;
    uint16_t adjust_left;
    uint32_t blit_mask;
    uint32_t blit_mask_not;
    uint32_t blit_byte;
    uint32_t blit_byte_next;
    uint32_t sprite_byte;

    uint8_t shift_right = s_bit >= fb_bit;
    if (shift_right) {
        adjust_right = s_bit - fb_bit;
        adjust_left = FB_WORD_SIZE - adjust_right;
        blit_mask_not = ((1 << adjust_left) - 1);
    } else {
        adjust_left = fb_bit - s_bit;
        adjust_right = FB_WORD_SIZE - adjust_left;
        blit_mask_not = ((1 << adjust_left) - 1);
    }
    blit_mask = ~ blit_mask_not;

    uint32_t fb_bp_ptr = fb_ptr;
    uint32_t s_bp_ptr = s_ptr;

    int op_case;
    if (fb_bit == 0 && s_bit == 0 && sw == FB_WORD_SIZE) {  // One word only
        op_case = CASE_WHOLE_WORD;
    } else if (fb_bit + sw < FB_WORD_SIZE) {
        op_case = CASE_ONE_WORD;
    } else {
        op_case = CASE_ALL;
    }

    for (uint16_t bp = 0; bp < fb_def->bit_planes; bp++) {
        uint32_t *fb = fb_def->bp[bp];

        fb_ptr = fb_bp_ptr;
        s_ptr = s_bp_ptr;
        for (uint16_t i = 0; i < sh; i++) {
            uint16_t remaining_bits = sw;
            uint32_t fb_start_ptr = fb_ptr;
            uint32_t s_start_ptr = s_ptr;

            switch (op_case) {
                case (CASE_WHOLE_WORD):
                    fb[fb_ptr] = foreground_colour & COLOUR_BIT_MASK
                        ? (background_colour & COLOUR_BIT_MASK
                            ? 0xffffffff
                            : sprite[s_ptr])
                        : (background_colour & COLOUR_BIT_MASK
                            ? ~sprite[s_ptr]
                            : 0x0);
                    break;
                case (CASE_ONE_WORD):
                    if (shift_right) {
                        blit_byte = foreground_colour & COLOUR_BIT_MASK
                        ? (background_colour & COLOUR_BIT_MASK
                            ? 0xffffffff
                            : sprite[s_ptr] >> adjust_right)
                        : (background_colour & COLOUR_BIT_MASK
                            ? ~sprite[s_ptr] >> adjust_right
                            : 0x0);
                        s_ptr++;
                        sprite_byte = foreground_colour & COLOUR_BIT_MASK
                        ? (background_colour & COLOUR_BIT_MASK
                            ? 0xffffffff
                            : sprite[s_ptr])
                        : (background_colour & COLOUR_BIT_MASK
                            ? ~sprite[s_ptr]
                            : 0x0);
                        blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;

                        blit_byte = blit_byte | (blit_byte_next & blit_mask);
                    } else {
                        blit_byte = foreground_colour & COLOUR_BIT_MASK
                        ? (background_colour & COLOUR_BIT_MASK
                            ? 0xffffffff
                            : sprite[s_ptr] << adjust_left)
                        : (background_colour & COLOUR_BIT_MASK
                            ? ~sprite[s_ptr] << adjust_left
                            : 0x0);
                    }

                    fb[fb_ptr] = (fb[fb_ptr] & (first_fb_mask | last_fb_mask)) | (blit_byte & (first_fb_mask_not & last_fb_mask_not));
                    break;
                default:
                    if (shift_right) {
                        blit_byte = foreground_colour & COLOUR_BIT_MASK
                        ? (background_colour & COLOUR_BIT_MASK
                            ? 0xffffffff
                            : sprite[s_ptr] >> adjust_right)
                        : (background_colour & COLOUR_BIT_MASK
                            ? ~sprite[s_ptr] >> adjust_right
                            : 0x0);
                        s_ptr++;
                        sprite_byte = foreground_colour & COLOUR_BIT_MASK
                        ? (background_colour & COLOUR_BIT_MASK
                            ? 0xffffffff
                            : sprite[s_ptr])
                        : (background_colour & COLOUR_BIT_MASK
                            ? ~sprite[s_ptr]
                            : 0x0);
                        s_ptr++;

                        // rotate right for adjust_right
                        blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;
                        blit_byte = blit_byte | (blit_byte_next & blit_mask);
                    } else {
                        sprite_byte = foreground_colour & COLOUR_BIT_MASK
                        ? (background_colour & COLOUR_BIT_MASK
                            ? 0xffffffff
                            : sprite[s_ptr])
                        : (background_colour & COLOUR_BIT_MASK
                            ? ~sprite[s_ptr]
                            : 0x0);
                        s_ptr++;

                        blit_byte = sprite_byte << adjust_left;
                        blit_byte_next = sprite_byte >> adjust_right;
                    }

                    fb[fb_ptr] = (fb[fb_ptr] & first_fb_mask) | (blit_byte & first_fb_mask_not);
                    fb_ptr++;

                    remaining_bits -= FB_WORD_SIZE - fb_bit;

                    while (remaining_bits >= FB_WORD_SIZE) {
                        blit_byte = blit_byte_next & blit_mask_not;

                        sprite_byte = foreground_colour & COLOUR_BIT_MASK
                        ? (background_colour & COLOUR_BIT_MASK
                            ? 0xffffffff
                            : sprite[s_ptr])
                        : (background_colour & COLOUR_BIT_MASK
                            ? ~sprite[s_ptr]
                            : 0x0);
                        s_ptr++;

                        // rotate right for adjust_right
                        blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;

                        blit_byte = blit_byte | (blit_byte_next & blit_mask);

                        fb[fb_ptr++] = blit_byte;

                        remaining_bits -= FB_WORD_SIZE;
                    }

                    if (remaining_bits > 0) {
                        blit_byte = blit_byte_next & blit_mask_not;

                        // Add condition here!
                        sprite_byte = foreground_colour & COLOUR_BIT_MASK
                        ? (background_colour & COLOUR_BIT_MASK
                            ? 0xffffffff
                            : sprite[s_ptr])
                        : (background_colour & COLOUR_BIT_MASK
                            ? ~sprite[s_ptr]
                            : 0x0);

                        // rotate right for adjust_right
                        blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;
                        blit_byte = blit_byte | (blit_byte_next & blit_mask);

                        fb[fb_ptr] = (fb[fb_ptr] & last_fb_mask) | (blit_byte & last_fb_mask_not);
                    }
            }
            fb_ptr = fb_start_ptr + fb_def->words_per_line;
            s_ptr = s_start_ptr + s_words_per_line;
        }
        foreground_colour >>= 1;
        background_colour >>= 1;
    }
}

void fb_blit_transparent(
    FrameBufferDef *fb_def,
    uint16_t x, uint16_t y,
    uint16_t sx, uint16_t sy,
    uint16_t sw, uint16_t sh,
    uint16_t s_words_per_line,
    const uint32_t *sprite,
    uint16_t foreground_colour) {

    uint16_t s_ptr = sy * s_words_per_line + sx / FB_WORD_SIZE;
    uint16_t s_bit = sx % FB_WORD_SIZE;

    uint16_t fb_ptr = y * fb_def->words_per_line + x / FB_WORD_SIZE;
    uint16_t fb_bit = x % FB_WORD_SIZE;

    uint16_t fb_last_bit = (x + sw) % FB_WORD_SIZE;

    uint32_t first_fb_mask = ((1 << (fb_bit)) - 1);
    uint32_t first_fb_mask_not = ~first_fb_mask;

    uint32_t last_fb_mask_not = ((1 << fb_last_bit) - 1);
    uint32_t last_fb_mask = ~ last_fb_mask_not;

    if (fb_bit + sw == FB_WORD_SIZE) {
        last_fb_mask = first_fb_mask;
        last_fb_mask_not = first_fb_mask_not;
    } else if (fb_bit == 0 && sw < FB_WORD_SIZE) {
        first_fb_mask = last_fb_mask;
        first_fb_mask_not = last_fb_mask_not;
    }

    uint16_t adjust_right;
    uint16_t adjust_left;
    uint32_t blit_mask;
    uint32_t blit_mask_not;
    uint32_t blit_byte;
    uint32_t blit_byte_next;
    uint32_t sprite_byte;

    uint8_t shift_right = s_bit >= fb_bit;
    if (shift_right) {
        adjust_right = s_bit - fb_bit;
        adjust_left = FB_WORD_SIZE - adjust_right;
        blit_mask_not = ((1 << adjust_left) - 1);
    } else {
        adjust_left = fb_bit - s_bit;
        adjust_right = FB_WORD_SIZE - adjust_left;
        blit_mask_not = ((1 << adjust_left) - 1);
    }
    blit_mask = ~ blit_mask_not;

    uint32_t fb_bp_ptr = fb_ptr;
    uint32_t s_bp_ptr = s_ptr;

    int op_case;
    if (fb_bit == 0 && s_bit == 0 && sw == FB_WORD_SIZE) {  // One word only
        op_case = CASE_WHOLE_WORD;
    } else if (fb_bit + sw < FB_WORD_SIZE) {
        op_case = CASE_ONE_WORD;
    } else {
        op_case = CASE_ALL;
    }

    for (uint16_t bp = 0; bp < fb_def->bit_planes; bp++) {
        uint32_t *fb = fb_def->bp[bp];

        fb_ptr = fb_bp_ptr;
        s_ptr = s_bp_ptr;
        for (uint16_t i = 0; i < sh; i++) {
            uint16_t remaining_bits = sw;
            uint32_t fb_start_ptr = fb_ptr;
            uint32_t s_start_ptr = s_ptr;

            switch (op_case) {
                case (CASE_WHOLE_WORD):
                    if (foreground_colour & COLOUR_BIT_MASK) {
                        fb[fb_ptr] |= sprite[s_ptr];
                    } else {
                        fb[fb_ptr] &= ~sprite[s_ptr];
                    }
                    break;
                case (CASE_ONE_WORD):
                    if (shift_right) {
                        blit_byte = sprite[s_ptr] >> adjust_right;
                        s_ptr++;
                        sprite_byte = sprite[s_ptr];
                        blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;
                        blit_byte = blit_byte | (blit_byte_next & blit_mask);
                    } else {
                        blit_byte = sprite[s_ptr] << adjust_left;
                    }

                    if (foreground_colour & COLOUR_BIT_MASK) {
                        fb[fb_ptr] |= (blit_byte & (first_fb_mask_not & last_fb_mask_not));
                    } else {
                        fb[fb_ptr] &= ~(blit_byte & (first_fb_mask_not & last_fb_mask_not));
                    }
                    break;
                default:
                    if (shift_right) {
                        blit_byte = sprite[s_ptr] >> adjust_right;
                        s_ptr++;
                        sprite_byte = sprite[s_ptr];
                        s_ptr++;

                        // rotate right for adjust_right
                        blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;
                        blit_byte = blit_byte | (blit_byte_next & blit_mask);
                    } else {
                        sprite_byte = sprite[s_ptr];
                        s_ptr++;

                        blit_byte = sprite_byte << adjust_left;
                        blit_byte_next = sprite_byte >> adjust_right;
                    }

                    if (foreground_colour & COLOUR_BIT_MASK) {
                        fb[fb_ptr++] |= (blit_byte & first_fb_mask_not);
                    } else {
                        fb[fb_ptr++] &= ~(blit_byte & first_fb_mask_not);
                    }

                    remaining_bits -= FB_WORD_SIZE - fb_bit;

                    while (remaining_bits >= FB_WORD_SIZE) {
                        blit_byte = blit_byte_next & blit_mask_not;

                        sprite_byte = sprite[s_ptr++];

                        // rotate right for adjust_right
                        blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;

                        blit_byte = blit_byte | (blit_byte_next & blit_mask);

                        if (foreground_colour & COLOUR_BIT_MASK) {
                            fb[fb_ptr++] |= blit_byte;
                        } else {
                            fb[fb_ptr++] &= ~blit_byte;
                        }

                        remaining_bits -= FB_WORD_SIZE;
                    }

                    if (remaining_bits > 0) {
                        blit_byte = blit_byte_next & blit_mask_not;

                        // Add condition here!
                        sprite_byte = sprite[s_ptr];

                        // rotate right for adjust_right
                        blit_byte_next = sprite_byte >> adjust_right | sprite_byte << adjust_left;
                        blit_byte = blit_byte | (blit_byte_next & blit_mask);

                        if (foreground_colour & COLOUR_BIT_MASK) {
                            fb[fb_ptr] |= (blit_byte & last_fb_mask_not);
                        } else {
                            fb[fb_ptr] &= ~(blit_byte & last_fb_mask_not);
                        }
                    }
            }
            fb_ptr = fb_start_ptr + fb_def->words_per_line;
            s_ptr = s_start_ptr + s_words_per_line;
        }
        foreground_colour >>= 1;
    }
}

void fb_draw_rectangle(
    FrameBufferDef *fb_def,
    uint16_t x, uint16_t y,
    uint16_t width, uint16_t height,
    uint16_t colour) {

    uint16_t fb_ptr = y * fb_def->words_per_line + x / FB_WORD_SIZE;
    uint16_t fb_bit = x % FB_WORD_SIZE;

    uint16_t fb_last_bit = (x + width) % FB_WORD_SIZE;

    uint32_t first_fb_mask = ((1 << fb_bit) - 1);
    uint32_t first_fb_mask_not = ~first_fb_mask;

    uint32_t last_fb_mask_not = ((1 << fb_last_bit) - 1);
    uint32_t last_fb_mask = ~ last_fb_mask_not;

    if (fb_bit + width == FB_WORD_SIZE) {
        last_fb_mask = first_fb_mask;
        last_fb_mask_not = first_fb_mask_not;
    } else if (fb_bit == 0 && width < FB_WORD_SIZE) {
        first_fb_mask = last_fb_mask;
        first_fb_mask_not = last_fb_mask_not;
    }


    uint32_t fb_bp_ptr = fb_ptr;
    for (uint16_t bp = 0; bp < fb_def->bit_planes; bp++) {
        uint32_t *fb = fb_def->bp[bp];

        fb_ptr = fb_bp_ptr;
        for (uint16_t i = 0; i < height; i++) {
            uint16_t remaining_bits = width;
            uint32_t fb_start_ptr = fb_ptr;

            uint32_t blit_byte = (colour & COLOUR_BIT_MASK) ? 0xffffffff : 0x0;

            if (fb_bit == 0 && width == FB_WORD_SIZE) {  // One word only
                fb[fb_ptr] = blit_byte;
            } else if (fb_bit + width < FB_WORD_SIZE) {  // sprite fits to one word in fb
                fb[fb_ptr] = (fb[fb_ptr] & (first_fb_mask | last_fb_mask)) | (blit_byte & (first_fb_mask_not & last_fb_mask_not));
            } else {
                fb[fb_ptr] = (fb[fb_ptr] & first_fb_mask) | (blit_byte & first_fb_mask_not);
                fb_ptr++;

                remaining_bits -= FB_WORD_SIZE - fb_bit;

                while (remaining_bits >= FB_WORD_SIZE) {
                    fb[fb_ptr++] = blit_byte;
                    remaining_bits -= FB_WORD_SIZE;
                }

                if (remaining_bits > 0) {
                    fb[fb_ptr] = (fb[fb_ptr] & last_fb_mask) | (blit_byte & last_fb_mask_not);
                }
            }
            fb_ptr = fb_start_ptr + fb_def->words_per_line;
        }
        colour >>= 1;
    }
}

void fb_clear_point(
    FrameBufferDef *fb_def,
    uint16_t x, uint16_t y) {

    uint32_t offset = y * fb_def->words_per_line + x / FB_WORD_SIZE;
    uint16_t bit_offset = x & 0x1f;
    uint32_t mask = 0x1;
    if (bit_offset > 0) {
        mask = mask << bit_offset;
    }
    mask = ~mask;
    for (int i = 0; i < fb_def->bit_planes; i++) {
        uint32_t *fb = fb_def->bp[i];
        fb[offset] = fb[offset] & mask;
    }
}

void fb_draw_point(
    FrameBufferDef *fb_def,
    uint16_t x, uint16_t y,
    uint16_t colour) {

    uint32_t offset = y * fb_def->words_per_line + x / FB_WORD_SIZE;
    uint16_t bit_offset = x & 0x1f;
    uint32_t source_mask = 0x1;
    uint32_t colour_mask = 0x1;
    if (bit_offset > 0) {
        source_mask = source_mask << bit_offset;
        colour_mask = colour_mask << bit_offset;
    }
    source_mask = ~source_mask;
    for (int i = 0; i < fb_def->bit_planes; i++) {
        uint32_t c_bit = colour & 0x1 ? 0xffffffff : 0x0;
        colour >>= 1;
        uint32_t *fb = fb_def->bp[i];
        fb[offset] = (fb[offset] & source_mask) | (c_bit & colour_mask);
    }
}
