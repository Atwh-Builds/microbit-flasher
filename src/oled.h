#pragma once
#include <stdbool.h>
#include <stdint.h>

#define OLED_W 128
#define OLED_H 64
#define OLED_COLS 21   // 6-pixel-wide characters per line
#define OLED_ROWS 8

bool oled_init(void);
void oled_clear(void);
void oled_text(int col, int row, const char *s, bool inverted);   // clipped to the line
void oled_fill_row(int row, bool on);
void oled_bar(int row, int percent);                              // progress bar on a text row
void oled_show(void);
