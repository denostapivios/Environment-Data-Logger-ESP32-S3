#ifndef BSP_CONFIG_H
#define BSP_CONFIG_H

#include "soc/gpio_num.h"
#include "hal/uart_types.h"

#define BSP_I2C_PORT            0
#define BSP_I2C_SDA_GPIO        GPIO_NUM_8
#define BSP_I2C_SCL_GPIO        GPIO_NUM_9
#define BSP_I2C_FREQ_HZ         400000

#define BSP_UART_PORT           UART_NUM_0
#define BSP_UART_TX_GPIO        GPIO_NUM_43
#define BSP_UART_RX_GPIO        GPIO_NUM_44
#define BSP_UART_BAUD_RATE      115200

#define BSP_TIMER_TICK_SEC      1
#define BSP_WDT_TIMEOUT_MS      5000
#define BSP_I2C_MAX_RETRIES     3

#endif // BSP_CONFIG_H
