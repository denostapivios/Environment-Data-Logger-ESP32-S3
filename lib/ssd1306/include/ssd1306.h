#ifndef SSD1306_H
#define SSD1306_H

#include "i_i2c.h"
#include "i_display.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SSD1306_I2C_ADDR_DEFAULT 0x3C
#define SSD1306_I2C_ADDR_ALT     0x3D

#define SSD1306_WIDTH  128
#define SSD1306_HEIGHT 64
#define SSD1306_PAGES  (SSD1306_HEIGHT / 8)
#define SSD1306_BUFFER_SIZE (SSD1306_WIDTH * SSD1306_PAGES)

typedef struct {
    i_i2c_bus_t *bus;
    uint8_t dev_addr;
    uint8_t buffer[SSD1306_BUFFER_SIZE];
    bool available;
} ssd1306_dev_t;

/**
 * @brief Initialize SSD1306 display controller
 */
status_err_t ssd1306_init(ssd1306_dev_t *dev, i_i2c_bus_t *bus, uint8_t dev_addr);

/**
 * @brief Clear framebuffer in RAM
 */
status_err_t ssd1306_clear(ssd1306_dev_t *dev);

/**
 * @brief Draw text string at specific column (0..127) and page row (0..7)
 */
status_err_t ssd1306_draw_string(ssd1306_dev_t *dev, uint8_t col, uint8_t page, const char *str);

/**
 * @brief Draw double-size (12x16 px) text string spanning 2 pages (page and page + 1)
 */
status_err_t ssd1306_draw_string_2x(ssd1306_dev_t *dev, uint8_t col, uint8_t page, const char *str);

/**
 * @brief Flush framebuffer to OLED via I2C
 */
status_err_t ssd1306_update(ssd1306_dev_t *dev);

/**
 * @brief Check if display is available
 */
bool ssd1306_is_available(ssd1306_dev_t *dev);

/**
 * @brief Fill i_display_t interface
 */
void ssd1306_get_display_interface(ssd1306_dev_t *dev, i_display_t *disp_if);

#ifdef __cplusplus
}
#endif

#endif // SSD1306_H
