#include "blit.h"
#include "font.h"


PackedFontChar find_char(const PackedFontChar* chars, uint16_t char_count, char c) {
    int first = 0;
    int last = char_count;
    int middle;
    char cc;

    while (first < last) {
        middle = ((last - first) / 2) + first;

        cc = chars[middle].id;

        if (cc == c) {
            return chars[middle];
        }

        if (cc > c) {
            if (last == middle) {
                return chars[2];
            }
            last = middle;
        } else {
            if (first == middle) {
                return chars[2];
            }
            first = middle;
        }
    }

    return chars[2];
}

int find_kerning(const PackedFontKerning* kernings, uint16_t kerning_count, char last_c, char c) {
    for (int i = 0; i < kerning_count; i++) {
        if (kernings[i].first == last_c && kernings[i].second == c) {
            return kernings[i].amount;
        }
    }
    return 0;
}

void fb_draw_string(
    FrameBufferDef *FB,
    uint16_t x, uint16_t y,
    Font* font, const char * str,
    uint16_t foreground_colour,
    uint16_t background_colour) {

    char c = 0;
    char last_c = 0;
    int kerning = 0;

    uint16_t kind = font->kind;

    if (kind == FONT_FIXED_WIDTH) {
        FixedWidthFont* fwf = (FixedWidthFont*)font;
        while (*str != '\0') {
            c = *str;

            uint32_t cy = (c - ' ') * fwf->height * fwf->words_per_line;

            fb_blit_colour(
                FB,
                x, y,
                0, cy,
                fwf->width, fwf->height,
                fwf->words_per_line, fwf->bitmap,
                foreground_colour,
                background_colour);
            x += fwf->width;
            str++;
        }
    } else if (kind == FONT_PACKED) {
        PackedFont* pf = (PackedFont*)font;
        while (*str != '\0') {
            last_c = c;
            c = *str;
            const PackedFontChar chr = find_char(pf->chars, pf->char_count, c);

            if (background_colour == Colour_TRANSPARENT) {
                fb_blit_transparent(
                    FB,
                    x + chr.xoffset, y + chr.yoffset,
                    chr.x, chr.y,
                    chr.width, chr.height,
                    pf->words_per_line, pf->bitmap,
                    foreground_colour);
            } else {
                fb_blit_colour(
                    FB,
                    x + chr.xoffset, y + chr.yoffset,
                    chr.x, chr.y,
                    chr.width, chr.height,
                    pf->words_per_line, pf->bitmap,
                    foreground_colour,
                    background_colour);
            }

            kerning = find_kerning(pf->kernings, pf->kerning_count, last_c, c);
            x += chr.xadvance + kerning;
            str++;
        }
    }
}

uint16_t get_line_width(Font* font, const char * str) {

    char c = 0;
    char last_c = 0;
    int kerning = 0;

    uint16_t kind = font->kind;
    uint16_t width = 0;

    if (kind == FONT_FIXED_WIDTH) {
        FixedWidthFont* fwf = (FixedWidthFont*)font;
        while (*str != '\0') {
            width += fwf->width;
            str++;
        }
    } else if (kind == FONT_PACKED) {
        PackedFont* pf = (PackedFont*)font;
        while (*str != '\0') {
            last_c = c;
            c = *str;
            const PackedFontChar chr = find_char(pf->chars, pf->char_count, c);
            kerning = find_kerning(pf->kernings, pf->kerning_count, last_c, c);
            width += chr.xadvance + kerning;
            str++;
        }
    }
    return width;
}

uint16_t get_line_height(Font* font) {
    uint16_t kind = font->kind;

    if (kind == FONT_FIXED_WIDTH) {
        FixedWidthFont* fwf = (FixedWidthFont*)font;
        return fwf->height;
    } else if (kind == FONT_PACKED) {
        PackedFont* pf = (PackedFont*)font;
        return pf->line_height;
    }
    return 0;
}
