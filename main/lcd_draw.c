#include "lcd_draw.h"

#include <stdio.h>
#include <string.h>

#include "lcd_pins.h"
#include "lcdfont.h"

void lcd_draw_point(uint16_t *frame_buffer, int x, int y, uint16_t color)
{
    if (frame_buffer == NULL || x < 0 || x >= LCD_H_RES ||
        y < 0 || y >= LCD_V_RES) {
        return;
    }
    frame_buffer[(size_t)y * LCD_H_RES + (size_t)x] = color;
}

void lcd_fill_rect(uint16_t *frame_buffer, int x, int y,
                   int width, int height, uint16_t color)
{
    for (int py = y; py < y + height; py++) {
        for (int px = x; px < x + width; px++) {
            lcd_draw_point(frame_buffer, px, py, color);
        }
    }
}

void lcd_show_char(uint16_t *frame_buffer, int x, int y,
                   char ch, uint8_t font_height, uint16_t color)
{
    uint8_t font_width;
    const unsigned char *glyph;
    unsigned int glyph_count;

    if (ch < ' ' || ch > '~') {
        ch = ' ';
    }

    unsigned int index = (unsigned char)ch - ' ';
    switch (font_height) {
    case 12:
        font_width = 6;
        glyph = ascii_1206[index];
        glyph_count = sizeof(ascii_1206[0]);
        break;
    case 16:
        font_width = 8;
        glyph = ascii_1608[index];
        glyph_count = sizeof(ascii_1608[0]);
        break;
    case 24:
        font_width = 12;
        glyph = ascii_2412[index];
        glyph_count = sizeof(ascii_2412[0]);
        break;
    case 32:
        font_width = 16;
        glyph = ascii_3216[index];
        glyph_count = sizeof(ascii_3216[0]);
        break;
    default:
        return;
    }

    int x0 = x;
    for (unsigned int i = 0; i < glyph_count; i++) {
        unsigned char bits = glyph[i];
        for (unsigned int bit = 0; bit < 8; bit++) {
            if ((bits & (1U << bit)) != 0) {
                lcd_draw_point(frame_buffer, x, y, color);
            }
            x++;
            if (x - x0 == font_width) {
                x = x0;
                y++;
                break;
            }
        }
    }
}

void lcd_show_string(uint16_t *frame_buffer, int x, int y,
                     const char *text, uint8_t font_height, uint16_t color)
{
    if (text == NULL) {
        return;
    }
    while (*text != '\0') {
        lcd_show_char(frame_buffer, x, y, *text, font_height, color);
        x += font_height / 2;
        text++;
    }
}

void lcd_show_int(uint16_t *frame_buffer, int x, int y,
                  uint32_t number, uint8_t length,
                  uint8_t font_height, uint16_t color)
{
    char text[11];
    snprintf(text, sizeof(text), "%lu", (unsigned long)number);

    size_t text_length = strlen(text);
    int start = length > text_length ? (int)length - (int)text_length : 0;
    for (uint8_t i = 0; i < length; i++) {
        char ch = i < (uint8_t)start ? ' ' :
                  text[(size_t)i - (size_t)start];
        lcd_show_char(frame_buffer, x + i * (font_height / 2), y,
                      ch, font_height, color);
    }
}

void lcd_show_float1(uint16_t *frame_buffer, int x, int y,
                     float number, uint8_t length,
                     uint8_t font_height, uint16_t color)
{
    char text[16];
    snprintf(text, sizeof(text), "%.*f", 1, number);

    size_t text_length = strlen(text);
    size_t start = text_length < length ? length - text_length : 0;
    for (uint8_t i = 0; i < length; i++) {
        char ch = i < start ? ' ' : text[(size_t)i - start];
        lcd_show_char(frame_buffer, x + i * (font_height / 2), y,
                      ch, font_height, color);
    }
}

void lcd_show_picture_rgb565(uint16_t *frame_buffer, int x, int y,
                             int width, int height,
                             const uint8_t rgb565[])
{
    if (frame_buffer == NULL || rgb565 == NULL || width <= 0 || height <= 0) {
        return;
    }

    for (int py = 0; py < height; py++) {
        for (int px = 0; px < width; px++) {
            size_t byte_index =
                ((size_t)py * (size_t)width + (size_t)px) * 2U;
            uint16_t pixel;

#if LCD_RGB565_MSB_FIRST
            // Image2LCD 常见 C 数组顺序：高字节在前
            pixel = (uint16_t)(((uint16_t)rgb565[byte_index] << 8) |
                               rgb565[byte_index + 1]);
#else
            // 若生成的是低字节在前
            pixel = (uint16_t)(((uint16_t)rgb565[byte_index + 1] << 8) |
                               rgb565[byte_index]);
#endif

            lcd_draw_point(frame_buffer, x + px, y + py, pixel);
        }
    }
}