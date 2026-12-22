#ifndef I_DISPLAY_H
#define I_DISPLAY_H

#include "common_types.h"

/**
 * @brief Abstract Monochrome Text/Graphics Display Interface
 */
typedef struct i_display {
    status_err_t (*init)(void *context);
    status_err_t (*clear)(void *context);
    status_err_t (*draw_string)(void *context, uint8_t col, uint8_t page, const char *str);
    status_err_t (*draw_string_2x)(void *context, uint8_t col, uint8_t page, const char *str);
    status_err_t (*update)(void *context);
    bool (*is_available)(void *context);
    void *user_data;
} i_display_t;

#endif // I_DISPLAY_H
