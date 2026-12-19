#pragma once

#include <stdint.h>

#ifndef LCD_RGB565_MSB_FIRST
#define LCD_RGB565_MSB_FIRST 0
#endif

void lcd_draw_point(uint16_t *frame_buffer, int x, int y, uint16_t color);
void lcd_fill_rect(uint16_t *frame_buffer, int x, int y,
                   int width, int height, uint16_t color);
void lcd_show_char(uint16_t *frame_buffer, int x, int y,
                   char ch, uint8_t font_height, uint16_t color);
void lcd_show_string(uint16_t *frame_buffer, int x, int y,
                     const char *text, uint8_t font_height, uint16_t color);
void lcd_show_int(uint16_t *frame_buffer, int x, int y,
                  uint32_t number, uint8_t length,
                  uint8_t font_height, uint16_t color);
void lcd_show_float1(uint16_t *frame_buffer, int x, int y,
                     float number, uint8_t length,
                     uint8_t font_height, uint16_t color);
void lcd_show_picture_rgb565(uint16_t *frame_buffer, int x, int y,
                             int width, int height,
                             const uint8_t rgb565[]);