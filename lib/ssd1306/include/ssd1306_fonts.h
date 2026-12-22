#ifndef SSD1306_FONTS_H
#define SSD1306_FONTS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FONT_CHAR_WIDTH  6
#define FONT_CHAR_HEIGHT 8

/**
 * @brief Get bitmap column data for ASCII character (32..127)
 * Each character is 6 columns wide, 8 bits tall (1 byte per column)
 */
const uint8_t *ssd1306_font_get_char(char c);

#ifdef __cplusplus
}
#endif

#endif // SSD1306_FONTS_H
