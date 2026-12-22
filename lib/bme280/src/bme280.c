#include "bme280.h"
#include <string.h>

#define BME280_REG_CHIP_ID      0xD0
#define BME280_REG_RESET        0xE0
#define BME280_REG_CTRL_HUM     0xF2
#define BME280_REG_STATUS       0xF3
#define BME280_REG_CTRL_MEAS    0xF4
#define BME280_REG_CONFIG       0xF5
#define BME280_REG_PRESS_MSB    0xF7

// Calibration register bases
#define BME280_REG_CALIB_T_P    0x88 // 0x88..0xA1 (26 bytes)
#define BME280_REG_CALIB_H1     0xA1
#define BME280_REG_CALIB_H2_H6  0xE1 // 0xE1..0xE7 (7 bytes)

static status_err_t read_calibration(bme280_dev_t *dev)
{
    uint8_t calib_buf1[26];
    status_err_t err = dev->bus->read(dev->bus->user_data, dev->dev_addr, BME280_REG_CALIB_T_P, calib_buf1, 26);
    if (err != STATUS_OK) {
        return err;
    }

    dev->calib.dig_T1 = (uint16_t)(calib_buf1[0] | (calib_buf1[1] << 8));
    dev->calib.dig_T2 = (int16_t)(calib_buf1[2] | (calib_buf1[3] << 8));
    dev->calib.dig_T3 = (int16_t)(calib_buf1[4] | (calib_buf1[5] << 8));

    dev->calib.dig_P1 = (uint16_t)(calib_buf1[6] | (calib_buf1[7] << 8));
    dev->calib.dig_P2 = (int16_t)(calib_buf1[8] | (calib_buf1[9] << 8));
    dev->calib.dig_P3 = (int16_t)(calib_buf1[10] | (calib_buf1[11] << 8));
    dev->calib.dig_P4 = (int16_t)(calib_buf1[12] | (calib_buf1[13] << 8));
    dev->calib.dig_P5 = (int16_t)(calib_buf1[14] | (calib_buf1[15] << 8));
    dev->calib.dig_P6 = (int16_t)(calib_buf1[16] | (calib_buf1[17] << 8));
    dev->calib.dig_P7 = (int16_t)(calib_buf1[18] | (calib_buf1[19] << 8));
    dev->calib.dig_P8 = (int16_t)(calib_buf1[20] | (calib_buf1[21] << 8));
    dev->calib.dig_P9 = (int16_t)(calib_buf1[22] | (calib_buf1[23] << 8));

    dev->calib.dig_H1 = calib_buf1[25]; // reg 0xA1

    uint8_t calib_buf2[7];
    err = dev->bus->read(dev->bus->user_data, dev->dev_addr, BME280_REG_CALIB_H2_H6, calib_buf2, 7);
    if (err != STATUS_OK) {
        return err;
    }

    dev->calib.dig_H2 = (int16_t)(calib_buf2[0] | (calib_buf2[1] << 8));
    dev->calib.dig_H3 = calib_buf2[2];
    dev->calib.dig_H4 = (int16_t)((calib_buf2[3] << 4) | (calib_buf2[4] & 0x0F));
    dev->calib.dig_H5 = (int16_t)((calib_buf2[5] << 4) | (calib_buf2[4] >> 4));
    dev->calib.dig_H6 = (int8_t)calib_buf2[6];

    return STATUS_OK;
}

status_err_t bme280_init(bme280_dev_t *dev, i_i2c_bus_t *bus, uint8_t dev_addr)
{
    if (dev == NULL || bus == NULL) {
        return STATUS_ERR_INVALID_ARG;
    }

    dev->bus = bus;
    dev->dev_addr = dev_addr;
    dev->chip_id = 0;
    dev->t_fine = 0;
    dev->initialized = false;

    // 1. Probe requested address, with automatic fallback 0x76 -> 0x77
    if (dev->bus->probe(dev->bus->user_data, dev->dev_addr) != STATUS_OK) {
        uint8_t alt_addr = (dev_addr == BME280_I2C_ADDR_DEFAULT)
                               ? BME280_I2C_ADDR_ALT
                               : BME280_I2C_ADDR_DEFAULT;
        if (dev->bus->probe(dev->bus->user_data, alt_addr) == STATUS_OK) {
            dev->dev_addr = alt_addr;
        } else {
            return STATUS_ERR_NOT_FOUND;
        }
    }

    // 2. Verify Chip ID
    uint8_t chip_id = 0;
    status_err_t err = dev->bus->read(dev->bus->user_data, dev->dev_addr, BME280_REG_CHIP_ID, &chip_id, 1);
    if (err != STATUS_OK) {
        return err;
    }

    dev->chip_id = chip_id;
    if (chip_id != BME280_CHIP_ID && chip_id != BMP280_CHIP_ID) {
        return STATUS_ERR_NOT_FOUND;
    }

    // 3. Read factory calibration data
    err = read_calibration(dev);
    if (err != STATUS_OK) {
        return err;
    }

    // 4. Configure sensor (config & ctrl_hum before ctrl_meas per Bosch datasheet)
    // config: standby 500ms (0x04 << 5), filter x4 (0x02 << 2) -> 0x88
    uint8_t config = (0x04 << 5) | (0x02 << 2);
    err = dev->bus->write(dev->bus->user_data, dev->dev_addr, BME280_REG_CONFIG, &config, 1);
    if (err != STATUS_OK) {
        return err;
    }

    // osrs_h = 1 (0x01)
    uint8_t ctrl_hum = 0x01;
    err = dev->bus->write(dev->bus->user_data, dev->dev_addr, BME280_REG_CTRL_HUM, &ctrl_hum, 1);
    if (err != STATUS_OK) {
        return err;
    }

    // osrs_t = 1 (0x01 << 5), osrs_p = 1 (0x01 << 2), mode = normal (0x03) -> 0x27
    uint8_t ctrl_meas = (0x01 << 5) | (0x01 << 2) | 0x03;
    err = dev->bus->write(dev->bus->user_data, dev->dev_addr, BME280_REG_CTRL_MEAS, &ctrl_meas, 1);
    if (err != STATUS_OK) {
        return err;
    }

    dev->initialized = true;
    return STATUS_OK;
}

// Bosch official integer compensation algorithm for Temperature
static int32_t compensate_temperature(bme280_dev_t *dev, int32_t adc_T)
{
    int32_t var1 = ((((adc_T >> 3) - ((int32_t)dev->calib.dig_T1 << 1))) * ((int32_t)dev->calib.dig_T2)) >> 11;
    int32_t var2 = (((((adc_T >> 4) - ((int32_t)dev->calib.dig_T1)) * ((adc_T >> 4) - ((int32_t)dev->calib.dig_T1))) >> 12) *
                    ((int32_t)dev->calib.dig_T3)) >> 14;
    dev->t_fine = var1 + var2;
    int32_t T = (dev->t_fine * 5 + 128) >> 8;
    return T; // in 0.01 degC
}

// Bosch official 64-bit integer compensation algorithm for Pressure
static uint32_t compensate_pressure(bme280_dev_t *dev, int32_t adc_P)
{
    int64_t var1 = ((int64_t)dev->t_fine) - 128000;
    int64_t var2 = var1 * var1 * (int64_t)dev->calib.dig_P6;
    var2 = var2 + ((var1 * (int64_t)dev->calib.dig_P5) << 17);
    var2 = var2 + (((int64_t)dev->calib.dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)dev->calib.dig_P3) >> 8) + ((var1 * (int64_t)dev->calib.dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)dev->calib.dig_P1) >> 33;

    if (var1 == 0) {
        return 0; // avoid division by zero
    }

    int64_t p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)dev->calib.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)dev->calib.dig_P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)dev->calib.dig_P7) << 4);
    return (uint32_t)p; // in Q24.8 format (Pa * 256)
}

// Bosch official integer compensation algorithm for Humidity
static uint32_t compensate_humidity(bme280_dev_t *dev, int32_t adc_H)
{
    int32_t v_x1_u32r = (dev->t_fine - ((int32_t)76800));
    v_x1_u32r = (((((adc_H << 14) - (((int32_t)dev->calib.dig_H4) << 20) - (((int32_t)dev->calib.dig_H5) * v_x1_u32r)) +
                   ((int32_t)16384)) >> 15) *
                 (((((((v_x1_u32r * ((int32_t)dev->calib.dig_H6)) >> 10) *
                      (((v_x1_u32r * ((int32_t)dev->calib.dig_H3)) >> 11) + ((int32_t)32768))) >> 10) +
                    ((int32_t)2097152)) * ((int32_t)dev->calib.dig_H2) + 8192) >> 14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * ((int32_t)dev->calib.dig_H1)) >> 4));
    v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
    v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
    return (uint32_t)(v_x1_u32r >> 12); // in Q22.10 format (% * 1024)
}

status_err_t bme280_read_data(bme280_dev_t *dev, float *temperature, float *humidity, float *pressure)
{
    if (dev == NULL || dev->bus == NULL) {
        return STATUS_ERR_INVALID_ARG;
    }

    if (!dev->initialized) {
        status_err_t reinit_err = bme280_init(dev, dev->bus, dev->dev_addr);
        if (reinit_err != STATUS_OK) {
            return reinit_err;
        }
    }

    uint8_t raw_buf[8];
    status_err_t err = dev->bus->read(dev->bus->user_data, dev->dev_addr, BME280_REG_PRESS_MSB, raw_buf, 8);
    if (err != STATUS_OK) {
        dev->initialized = false;
        return err;
    }

    int32_t adc_P = (int32_t)((((uint32_t)raw_buf[0]) << 12) | (((uint32_t)raw_buf[1]) << 4) | (((uint32_t)raw_buf[2]) >> 4));
    int32_t adc_T = (int32_t)((((uint32_t)raw_buf[3]) << 12) | (((uint32_t)raw_buf[4]) << 4) | (((uint32_t)raw_buf[5]) >> 4));
    int32_t adc_H = (int32_t)((((uint32_t)raw_buf[6]) << 8) | ((uint32_t)raw_buf[7]));

    // Temperature must be compensated first to update t_fine
    int32_t t_val = compensate_temperature(dev, adc_T);
    uint32_t p_val = compensate_pressure(dev, adc_P);
    uint32_t h_val = compensate_humidity(dev, adc_H);

    if (temperature != NULL) {
        *temperature = (float)t_val / 100.0f; // °C
    }
    if (pressure != NULL) {
        // p_val is in Pa * 256. To get hPa: (p_val / 256.0f) / 100.0f
        *pressure = ((float)p_val / 256.0f) / 100.0f; // hPa
    }
    if (humidity != NULL) {
        // h_val is in % * 1024
        *humidity = (float)h_val / 1024.0f; // %
    }

    return STATUS_OK;
}

static status_err_t sensor_if_init(void *context)
{
    bme280_dev_t *dev = (bme280_dev_t *)context;
    if (dev != NULL && dev->initialized) {
        return STATUS_OK;
    }
    return bme280_init(dev, dev->bus, dev->dev_addr);
}

static status_err_t sensor_if_read(void *context, float *temp, float *hum, float *press)
{
    bme280_dev_t *dev = (bme280_dev_t *)context;
    return bme280_read_data(dev, temp, hum, press);
}

void bme280_get_sensor_interface(bme280_dev_t *dev, i_sensor_t *sensor_if)
{
    if (sensor_if == NULL) {
        return;
    }
    sensor_if->init = sensor_if_init;
    sensor_if->read = sensor_if_read;
    sensor_if->user_data = dev;
}
