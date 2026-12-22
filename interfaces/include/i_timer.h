#ifndef I_TIMER_H
#define I_TIMER_H

#include "common_types.h"

typedef void (*timer_callback_t)(void *arg);

/**
 * @brief Abstract Hardware Periodic Timer Interface
 */
typedef struct i_timer {
    status_err_t (*init)(void *context, uint32_t period_ms, timer_callback_t cb, void *arg);
    status_err_t (*start)(void *context);
    status_err_t (*stop)(void *context);
    void *user_data;
} i_timer_t;

#endif // I_TIMER_H
