#ifndef I_RTC_H
#define I_RTC_H

#include <time.h>
#include "common_types.h"

/**
 * @brief Abstract Real-Time Clock Interface
 */
typedef struct i_rtc {
    status_err_t (*init)(void *context);
    status_err_t (*get_time)(void *context, time_t *out_time);
    status_err_t (*set_time)(void *context, time_t in_time);
    bool (*is_available)(void *context);
    void *user_data;
} i_rtc_t;

#endif // I_RTC_H
