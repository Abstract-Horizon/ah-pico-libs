#ifndef __CONSOLE_H
#define __CONSOLE_H

#include <stdbool.h>

#define CONSOLE_WIDTH 40
#define CONSOLE_HEIGHT 20

extern char console[CONSOLE_HEIGHT][CONSOLE_WIDTH];
extern bool console_changed[CONSOLE_HEIGHT];
extern uint16_t console_x;
extern uint16_t console_y;

void console_clear_with(char c);
void console_clear();
void console_scroll_up();
void console_update();
void console_print_at(uint16_t x, uint16_t y, const char *str);
void console_print(const char *str);

#endif
