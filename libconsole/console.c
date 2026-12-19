#include "blit.h"
#include "console.h"


char console[CONSOLE_HEIGHT][CONSOLE_WIDTH];
bool console_changed[CONSOLE_HEIGHT];
uint16_t console_x = 0;
uint16_t console_y = 0;


Font* console_font = (Font*)&Font_24_16_Console;

void console_clear_with(char c) {
    for (int y = 0; y < 20; y++) {
        for (int x = 0; x < 36; x++) {
            console[y][x] = c;
        }
        console[y][36] = 0;
        console_changed[y] = 1;
    }
    console_x = 0;
    console_y = 0;
}

void console_clear() {
    console_clear_with(32);
}

void console_scroll_up() {
    console_changed[0] = 1;
    for (int y = 1; y < 20; y++) {
        console_changed[y] = 1;
        for (int x = 0; x < 36; x++) {
            console[y - 1][x] = console[y][x];
        }
    }
    for (int x = 0; x < 36; x++) {
        console[19][x] = 32;
    }
}

void console_update() {
    for (int y = 0; y < 20; y++) {
        if (console_changed[y]) {
            console_changed[y] = 0;
            fb_draw_string(
                0, 24 * y,
                console_font, console[y],
                Colour_WHITE, Colour_BLACK);
        }
    }
}

void console_print_at(uint16_t x, uint16_t y, const char *str) {
    char c = *str;
    str ++;
    console_changed[y] = 1;
    while (c != 0) {
        if (c >= 32) {
            console[y][x] = c;
            x++;
            if (x >= CONSOLE_WIDTH) {
                x = 0;
                y++;
                if (y >= CONSOLE_HEIGHT) {
                    console_scroll_up();
                    y--;
                }
                console_changed[y] = 1;
            }
        } else if (c == 10) {
            if (x < CONSOLE_WIDTH - 1) {
                for (int i = x; x < CONSOLE_WIDTH; x++) {
                    console[y][i] = 32;
                    console_changed[y] = 1;
                }
            }
            x = 0;
            y++;
            if (y >= CONSOLE_HEIGHT) {
                console_scroll_up();
                y--;
            }
        } else if (c == 8) {
            x--;
            if (x < 0) {
                x = CONSOLE_WIDTH - 1;
                y--;
                if (y < 0) {
                     y = 0;
                }
            }
        }
        c = *str;
        str++;
    }
    console_x = x;
    console_y = y;
}

void console_print(const char *str) {
    console_print_at(console_x, console_y, str);
}