#ifndef I_I2C_H
#define I_I2C_H

#include "common_types.h"

/**
 * @brief Hardware Abstraction Layer for I2C Bus transactions
 */
typedef struct i_i2c_bus {
    /**
     * @brief Read data from device register
     */
    status_err_t (*read)(void *context, uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, size_t len);

    /**
     * @brief Write data to device register
     */
    status_err_t (*write)(void *context, uint8_t dev_addr, uint8_t reg_addr, const uint8_t *data, size_t len);

    /**
     * @brief Write raw bytes directly to device without specific register prefix
     */
    status_err_t (*write_raw)(void *context, uint8_t dev_addr, const uint8_t *data, size_t len);

    /**
     * @brief Probe device existence on bus (checks ACK)
     */
    status_err_t (*probe)(void *context, uint8_t dev_addr);

    /**
     * @brief Execute bus recovery sequence if bus hung
     */
    status_err_t (*recover)(void *context);

    void *user_data;
} i_i2c_bus_t;

#endif // I_I2C_H
