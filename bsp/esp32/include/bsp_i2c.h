#ifndef BSP_I2C_H
#define BSP_I2C_H

#include "i_i2c.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize ESP32-S3 I2C Master bus on GPIO8 (SDA) and GPIO9 (SCL)
 */
status_err_t bsp_i2c_init(void);

/**
 * @brief Get abstraction interface for I2C bus
 */
i_i2c_bus_t *bsp_i2c_get_interface(void);

/**
 * @brief Get total hardware I2C transaction error count
 */
uint32_t bsp_i2c_get_error_count(void);

/**
 * @brief Scan I2C bus and log all detected 7-bit device addresses
 */
void bsp_i2c_scan(void);

#ifdef __cplusplus
}
#endif

#endif // BSP_I2C_H
