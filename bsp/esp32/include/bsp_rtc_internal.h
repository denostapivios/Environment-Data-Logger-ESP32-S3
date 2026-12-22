#ifndef BSP_RTC_INTERNAL_H
#define BSP_RTC_INTERNAL_H

#include "i_rtc.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize internal ESP32 RTC/system time fallback
 */
status_err_t bsp_rtc_internal_init(void);

/**
 * @brief Read current time from ESP32 internal system time
 */
status_err_t bsp_rtc_internal_get_time(time_t *out_time);

/**
 * @brief Set ESP32 internal system time (e.g. synchronized from DS3231)
 */
status_err_t bsp_rtc_internal_set_time(time_t in_time);

/**
 * @brief Get internal RTC fallback interface
 */
i_rtc_t *bsp_rtc_internal_get_interface(void);

#ifdef __cplusplus
}
#endif

#endif // BSP_RTC_INTERNAL_H
