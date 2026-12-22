#ifndef DS3231_H
#define DS3231_H

#include <time.h>
#include "i_i2c.h"
#include "i_rtc.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DS3231_I2C_ADDR 0x68

typedef struct {
    i_i2c_bus_t *bus;
    uint8_t dev_addr;
    bool available;
    bool lost_power;
} ds3231_dev_t;

/**
 * @brief Initialize DS3231 RTC module
 */
status_err_t ds3231_init(ds3231_dev_t *dev, i_i2c_bus_t *bus, uint8_t dev_addr);

/**
 * @brief Read current date/time from DS3231 into time_t
 */
status_err_t ds3231_get_time(ds3231_dev_t *dev, time_t *time_out);

/**
 * @brief Set DS3231 date/time from time_t
 */
status_err_t ds3231_set_time(ds3231_dev_t *dev, time_t time_in);

/**
 * @brief Check if DS3231 is responding and operational
 */
bool ds3231_is_available(ds3231_dev_t *dev);

/**
 * @brief Fill i_rtc_t interface
 */
void ds3231_get_rtc_interface(ds3231_dev_t *dev, i_rtc_t *rtc_if);

#ifdef __cplusplus
}
#endif

#endif // DS3231_H
