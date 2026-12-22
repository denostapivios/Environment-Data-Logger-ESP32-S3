#ifndef BSP_WATCHDOG_H
#define BSP_WATCHDOG_H

#include "i_watchdog.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize Task Watchdog Timer with specified timeout and subscribe calling task
 * @param timeout_ms Timeout in milliseconds (e.g. 5000)
 */
status_err_t bsp_watchdog_init(uint32_t timeout_ms);

/**
 * @brief Reset/feed the task watchdog timer
 */
status_err_t bsp_watchdog_feed(void);

/**
 * @brief Log chip reset reason diagnostics
 */
void bsp_watchdog_log_reset_reason(void);

/**
 * @brief Get watchdog abstraction interface
 */
i_watchdog_t *bsp_watchdog_get_interface(void);

#ifdef __cplusplus
}
#endif

#endif // BSP_WATCHDOG_H
