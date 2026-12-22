#ifndef I_LOGGER_H
#define I_LOGGER_H

#include "common_types.h"

/**
 * @brief Abstract Telemetry Logger Interface (e.g. UART)
 */
typedef struct i_logger {
    status_err_t (*init)(void *context);
    status_err_t (*log)(void *context, const char *message);
    void *user_data;
} i_logger_t;

#endif // I_LOGGER_H
