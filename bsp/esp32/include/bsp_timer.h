#ifndef BSP_TIMER_H
#define BSP_TIMER_H

#include "i_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize 5-second hardware GPTimer with task notification signal
 * @param target_task FreeRTOS task handle to notify from ISR
 */
status_err_t bsp_timer_init(TaskHandle_t target_task);

/**
 * @brief Start hardware periodic timer
 */
status_err_t bsp_timer_start(void);

/**
 * @brief Stop hardware periodic timer
 */
status_err_t bsp_timer_stop(void);

/**
 * @brief Wait for the 5-second timer event
 * Blocks task until hardware timer ISR signals.
 */
bool bsp_timer_wait_event(uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif // BSP_TIMER_H
