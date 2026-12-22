#include "ds3231.h"
#include "time_formatter.h"
#include <string.h>

#define DS3231_REG_TIME     0x00
#define DS3231_REG_CONTROL  0x0E
#define DS3231_REG_STATUS   0x0F

status_err_t ds3231_init(ds3231_dev_t *dev, i_i2c_bus_t *bus, uint8_t dev_addr)
{
    if (dev == NULL || bus == NULL) {
        return STATUS_ERR_INVALID_ARG;
    }

    dev->bus = bus;
    dev->dev_addr = dev_addr;
    dev->available = false;
    dev->lost_power = false;

    // Check device presence
    status_err_t err = dev->bus->probe(dev->bus->user_data, dev->dev_addr);
    if (err != STATUS_OK) {
        return err;
    }

    // Ensure oscillator is enabled on battery backup (EOSC bit 7 = 0)
    uint8_t ctrl = 0;
    err = dev->bus->read(dev->bus->user_data, dev->dev_addr, DS3231_REG_CONTROL, &ctrl, 1);
    if (err != STATUS_OK) {
        return err;
    }
    if (ctrl & 0x80) {
        ctrl &= (uint8_t)~0x80;
        dev->bus->write(dev->bus->user_data, dev->dev_addr, DS3231_REG_CONTROL, &ctrl, 1);
    }

    // Read status register to check Oscillator Stop Flag (OSF)
    uint8_t status = 0;
    err = dev->bus->read(dev->bus->user_data, dev->dev_addr, DS3231_REG_STATUS, &status, 1);
    if (err != STATUS_OK) {
        return err;
    }

    if (status & 0x80) {
        // Oscillator was stopped or lost power; remember flag and clear OSF bit
        dev->lost_power = true;
        status &= (uint8_t)~0x80;
        dev->bus->write(dev->bus->user_data, dev->dev_addr, DS3231_REG_STATUS, &status, 1);
    }

    dev->available = true;
    return STATUS_OK;
}

status_err_t ds3231_get_time(ds3231_dev_t *dev, time_t *time_out)
{
    if (dev == NULL || !dev->available || time_out == NULL) {
        return STATUS_ERR_NOT_INITIALIZED;
    }

    uint8_t regs[7];
    status_err_t err = dev->bus->read(dev->bus->user_data, dev->dev_addr, DS3231_REG_TIME, regs, 7);
    if (err != STATUS_OK) {
        dev->available = false;
        return err;
    }

    struct tm tm_val;
    memset(&tm_val, 0, sizeof(struct tm));

    tm_val.tm_sec  = time_bcd2bin(regs[0] & 0x7F);
    tm_val.tm_min  = time_bcd2bin(regs[1] & 0x7F);
    // 24-hour mode: mask out bits 6 (12/24 flag) and 7
    tm_val.tm_hour = time_bcd2bin(regs[2] & 0x3F);
    tm_val.tm_wday = (time_bcd2bin(regs[3] & 0x07)) - 1;
    tm_val.tm_mday = time_bcd2bin(regs[4] & 0x3F);
    tm_val.tm_mon  = (time_bcd2bin(regs[5] & 0x1F)) - 1; // 0..11
    tm_val.tm_year = time_bcd2bin(regs[6]) + 100; // years since 1900 (2000 + yr - 1900)

    time_t t = mktime(&tm_val);
    if (t == (time_t)-1) {
        return STATUS_ERR_GENERIC;
    }

    *time_out = t;
    return STATUS_OK;
}

status_err_t ds3231_set_time(ds3231_dev_t *dev, time_t time_in)
{
    if (dev == NULL || !dev->available) {
        return STATUS_ERR_NOT_INITIALIZED;
    }

    struct tm tm_val;
    if (gmtime_r(&time_in, &tm_val) == NULL) {
        return STATUS_ERR_INVALID_ARG;
    }

    uint8_t regs[7];
    regs[0] = time_bin2bcd((uint8_t)tm_val.tm_sec);
    regs[1] = time_bin2bcd((uint8_t)tm_val.tm_min);
    regs[2] = time_bin2bcd((uint8_t)tm_val.tm_hour); // 24-hr format (bit 6 = 0)
    regs[3] = time_bin2bcd((uint8_t)(tm_val.tm_wday + 1));
    regs[4] = time_bin2bcd((uint8_t)tm_val.tm_mday);
    regs[5] = time_bin2bcd((uint8_t)(tm_val.tm_mon + 1));
    regs[6] = time_bin2bcd((uint8_t)(tm_val.tm_year >= 100 ? (tm_val.tm_year - 100) : 0));

    return dev->bus->write(dev->bus->user_data, dev->dev_addr, DS3231_REG_TIME, regs, 7);
}

bool ds3231_is_available(ds3231_dev_t *dev)
{
    return (dev != NULL && dev->available);
}

static status_err_t rtc_if_init(void *context)
{
    ds3231_dev_t *dev = (ds3231_dev_t *)context;
    if (dev != NULL && dev->available) {
        return STATUS_OK;
    }
    return ds3231_init(dev, dev->bus, dev->dev_addr);
}

static status_err_t rtc_if_get_time(void *context, time_t *time_out)
{
    ds3231_dev_t *dev = (ds3231_dev_t *)context;
    return ds3231_get_time(dev, time_out);
}

static status_err_t rtc_if_set_time(void *context, time_t time_in)
{
    ds3231_dev_t *dev = (ds3231_dev_t *)context;
    return ds3231_set_time(dev, time_in);
}

static bool rtc_if_is_available(void *context)
{
    ds3231_dev_t *dev = (ds3231_dev_t *)context;
    return ds3231_is_available(dev);
}

void ds3231_get_rtc_interface(ds3231_dev_t *dev, i_rtc_t *rtc_if)
{
    if (rtc_if == NULL) {
        return;
    }
    rtc_if->init = rtc_if_init;
    rtc_if->get_time = rtc_if_get_time;
    rtc_if->set_time = rtc_if_set_time;
    rtc_if->is_available = rtc_if_is_available;
    rtc_if->user_data = dev;
}
