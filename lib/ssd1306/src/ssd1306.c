#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <string.h>

#define SSD1306_CMD_STREAM   0x00
#define SSD1306_DATA_STREAM  0x40

static status_err_t send_command(ssd1306_dev_t *dev, uint8_t cmd)
{
    uint8_t buf[2] = {SSD1306_CMD_STREAM, cmd};
    return dev->bus->write_raw(dev->bus->user_data, dev->dev_addr, buf, 2);
}

static status_err_t send_command_list(ssd1306_dev_t *dev, const uint8_t *cmds, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        status_err_t err = send_command(dev, cmds[i]);
        if (err != STATUS_OK) {
            return err;
        }
    }
    return STATUS_OK;
}

status_err_t ssd1306_init(ssd1306_dev_t *dev, i_i2c_bus_t *bus, uint8_t dev_addr)
{
    if (dev == NULL || bus == NULL) {
        return STATUS_ERR_INVALID_ARG;
    }

    dev->bus = bus;
    dev->dev_addr = dev_addr;
    dev->available = false;
    memset(dev->buffer, 0, sizeof(dev->buffer));

    // Probe address (try requested, or fallback 0x3D if 0x3C fails)
    if (dev->bus->probe(dev->bus->user_data, dev->dev_addr) != STATUS_OK) {
        if (dev_addr == SSD1306_I2C_ADDR_DEFAULT) {
            if (dev->bus->probe(dev->bus->user_data, SSD1306_I2C_ADDR_ALT) == STATUS_OK) {
                dev->dev_addr = SSD1306_I2C_ADDR_ALT;
            } else {
                return STATUS_ERR_NOT_FOUND;
            }
        } else {
            return STATUS_ERR_NOT_FOUND;
        }
    }

    // SSD1306 128x64 initialization sequence
    static const uint8_t init_sequence[] = {
        0xAE,       // Display OFF
        0xD5, 0x80, // Set display clock divide ratio/oscillator frequency
        0xA8, 0x3F, // Set multiplex ratio (1 to 64) -> 64MUX
        0xD3, 0x00, // Set display offset -> 0
        0x40,       // Set start line address (0x40)
        0x8D, 0x14, // Enable charge pump regulator
        0x20, 0x00, // Set Memory Addressing Mode -> Horizontal
        0xA1,       // Set Segment Re-map -> col 127 mapped to SEG0
        0xC8,       // Set COM Output Scan Direction -> remapped mode
        0xDA, 0x12, // Set COM pins hardware configuration
        0x81, 0x7F, // Set contrast control
        0xD9, 0xF1, // Set pre-charge period
        0xDB, 0x40, // Set VCOMH deselect level
        0xA4,       // Entire display ON resume
        0xA6,       // Normal display (not inverted)
        0x2E,       // Deactivate scroll
        0xAF        // Display ON
    };

    status_err_t err = send_command_list(dev, init_sequence, sizeof(init_sequence));
    if (err != STATUS_OK) {
        return err;
    }

    dev->available = true;
    ssd1306_clear(dev);
    ssd1306_update(dev);
    return STATUS_OK;
}

status_err_t ssd1306_clear(ssd1306_dev_t *dev)
{
    if (dev == NULL) {
        return STATUS_ERR_INVALID_ARG;
    }
    memset(dev->buffer, 0, sizeof(dev->buffer));
    return STATUS_OK;
}

status_err_t ssd1306_draw_string(ssd1306_dev_t *dev, uint8_t col, uint8_t page, const char *str)
{
    if (dev == NULL || str == NULL || page >= SSD1306_PAGES || col >= SSD1306_WIDTH) {
        return STATUS_ERR_INVALID_ARG;
    }

    uint8_t curr_col = col;
    while (*str && (curr_col + FONT_CHAR_WIDTH <= SSD1306_WIDTH)) {
        const uint8_t *glyph = ssd1306_font_get_char(*str);
        for (int i = 0; i < FONT_CHAR_WIDTH; i++) {
            dev->buffer[page * SSD1306_WIDTH + curr_col + i] = glyph[i];
        }
        curr_col += FONT_CHAR_WIDTH;
        str++;
    }

    return STATUS_OK;
}

static uint8_t double_nibble(uint8_t nibble)
{
    uint8_t out = 0;
    for (int k = 0; k < 4; k++) {
        if (nibble & (1U << k)) {
            out |= (uint8_t)(0x03U << (2 * k));
        }
    }
    return out;
}

status_err_t ssd1306_draw_string_2x(ssd1306_dev_t *dev, uint8_t col, uint8_t page, const char *str)
{
    if (dev == NULL || str == NULL || (page + 1) >= SSD1306_PAGES || col >= SSD1306_WIDTH) {
        return STATUS_ERR_INVALID_ARG;
    }

    uint8_t curr_col = col;
    while (*str && (curr_col + (FONT_CHAR_WIDTH * 2) <= SSD1306_WIDTH)) {
        const uint8_t *glyph = ssd1306_font_get_char(*str);
        for (int i = 0; i < FONT_CHAR_WIDTH; i++) {
            uint8_t top = double_nibble(glyph[i] & 0x0FU);
            uint8_t bot = double_nibble((glyph[i] >> 4) & 0x0FU);
            size_t col_idx = (size_t)curr_col + (size_t)(2 * i);

            dev->buffer[page * SSD1306_WIDTH + col_idx] = top;
            dev->buffer[page * SSD1306_WIDTH + col_idx + 1] = top;
            dev->buffer[(page + 1) * SSD1306_WIDTH + col_idx] = bot;
            dev->buffer[(page + 1) * SSD1306_WIDTH + col_idx + 1] = bot;
        }
        curr_col += (uint8_t)(FONT_CHAR_WIDTH * 2);
        str++;
    }

    return STATUS_OK;
}

status_err_t ssd1306_update(ssd1306_dev_t *dev)
{
    if (dev == NULL || !dev->available) {
        return STATUS_ERR_NOT_INITIALIZED;
    }

    // Set column address (0..127)
    uint8_t col_cmd[] = {0x21, 0, SSD1306_WIDTH - 1};
    status_err_t err = send_command_list(dev, col_cmd, sizeof(col_cmd));
    if (err != STATUS_OK) {
        dev->available = false;
        return err;
    }

    // Set page address (0..7)
    uint8_t page_cmd[] = {0x22, 0, SSD1306_PAGES - 1};
    err = send_command_list(dev, page_cmd, sizeof(page_cmd));
    if (err != STATUS_OK) {
        dev->available = false;
        return err;
    }

    // Transmit buffer in 64-byte chunks with 0x40 control byte
    uint8_t chunk_buf[65];
    chunk_buf[0] = SSD1306_DATA_STREAM;

    for (size_t offset = 0; offset < SSD1306_BUFFER_SIZE; offset += 64) {
        size_t chunk_size = 64;
        if (offset + chunk_size > SSD1306_BUFFER_SIZE) {
            chunk_size = SSD1306_BUFFER_SIZE - offset;
        }

        memcpy(&chunk_buf[1], &dev->buffer[offset], chunk_size);
        err = dev->bus->write_raw(dev->bus->user_data, dev->dev_addr, chunk_buf, chunk_size + 1);
        if (err != STATUS_OK) {
            dev->available = false;
            return err;
        }
    }

    return STATUS_OK;
}

bool ssd1306_is_available(ssd1306_dev_t *dev)
{
    return (dev != NULL && dev->available);
}

static status_err_t disp_if_init(void *context)
{
    ssd1306_dev_t *dev = (ssd1306_dev_t *)context;
    if (dev != NULL && dev->available) {
        return STATUS_OK;
    }
    return ssd1306_init(dev, dev->bus, dev->dev_addr);
}

static status_err_t disp_if_clear(void *context)
{
    ssd1306_dev_t *dev = (ssd1306_dev_t *)context;
    return ssd1306_clear(dev);
}

static status_err_t disp_if_draw_string(void *context, uint8_t col, uint8_t page, const char *str)
{
    ssd1306_dev_t *dev = (ssd1306_dev_t *)context;
    return ssd1306_draw_string(dev, col, page, str);
}

static status_err_t disp_if_draw_string_2x(void *context, uint8_t col, uint8_t page, const char *str)
{
    ssd1306_dev_t *dev = (ssd1306_dev_t *)context;
    return ssd1306_draw_string_2x(dev, col, page, str);
}

static status_err_t disp_if_update(void *context)
{
    ssd1306_dev_t *dev = (ssd1306_dev_t *)context;
    return ssd1306_update(dev);
}

static bool disp_if_is_available(void *context)
{
    ssd1306_dev_t *dev = (ssd1306_dev_t *)context;
    return ssd1306_is_available(dev);
}

void ssd1306_get_display_interface(ssd1306_dev_t *dev, i_display_t *disp_if)
{
    if (disp_if == NULL) {
        return;
    }
    disp_if->init = disp_if_init;
    disp_if->clear = disp_if_clear;
    disp_if->draw_string = disp_if_draw_string;
    disp_if->draw_string_2x = disp_if_draw_string_2x;
    disp_if->update = disp_if_update;
    disp_if->is_available = disp_if_is_available;
    disp_if->user_data = dev;
}
