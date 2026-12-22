#ifndef BSP_UART_H
#define BSP_UART_H

#include "i_logger.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize UART interface on GPIO43 (TX) at 115200 baud 8N1
 */
status_err_t bsp_uart_init(void);

/**
 * @brief Write log string to UART
 */
status_err_t bsp_uart_log(const char *message);

/**
 * @brief Get logger interface instance
 */
i_logger_t *bsp_uart_get_logger_interface(void);

#ifdef __cplusplus
}
#endif

#endif // BSP_UART_H
