#ifndef BME280_H
#define BME280_H

#include "i_i2c.h"
#include "i_sensor.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BME280_I2C_ADDR_DEFAULT 0x76
#define BME280_I2C_ADDR_ALT     0x77
#define BME280_CHIP_ID          0x60
#define BMP280_CHIP_ID          0x58

typedef struct {
    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;
    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;
    uint8_t  dig_H1;
    int16_t  dig_H2;
    uint8_t  dig_H3;
    int16_t  dig_H4;
    int16_t  dig_H5;
    int8_t   dig_H6;
} bme280_calib_data_t;

typedef struct {
    i_i2c_bus_t *bus;
    uint8_t dev_addr;
    uint8_t chip_id;
    bme280_calib_data_t calib;
    int32_t t_fine;
    bool initialized;
} bme280_dev_t;

/**
 * @brief Initialize BME280 device
 */
status_err_t bme280_init(bme280_dev_t *dev, i_i2c_bus_t *bus, uint8_t dev_addr);

/**
 * @brief Read temperature (°C), humidity (%), and pressure (hPa)
 */
status_err_t bme280_read_data(bme280_dev_t *dev, float *temperature, float *humidity, float *pressure);

/**
 * @brief Fill i_sensor_t interface instance
 */
void bme280_get_sensor_interface(bme280_dev_t *dev, i_sensor_t *sensor_if);

#ifdef __cplusplus
}
#endif

#endif // BME280_H
