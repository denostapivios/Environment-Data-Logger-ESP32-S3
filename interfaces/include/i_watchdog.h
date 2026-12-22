#ifndef I_WATCHDOG_H
#define I_WATCHDOG_H

#include "common_types.h"

/**
 * @brief Abstract Task Watchdog Timer Interface
 */
typedef struct i_watchdog {
    status_err_t (*init)(void *context, uint32_t timeout_ms);
    status_err_t (*feed)(void *context);
    void *user_data;
} i_watchdog_t;

#endif // I_WATCHDOG_H
