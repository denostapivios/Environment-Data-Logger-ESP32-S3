#include "time_formatter.h"
#include <stdio.h>
#include <string.h>

void time_format_hms(time_t raw_time, char *buffer, size_t max_len)
{
    if (buffer == NULL || max_len < 9) {
        return;
    }

    struct tm timeinfo;
    // Use gmtime_r for thread safety and consistent representation
    if (gmtime_r(&raw_time, &timeinfo) != NULL) {
        snprintf(buffer, max_len, "%02d:%02d:%02d",
                 timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    } else {
        snprintf(buffer, max_len, "00:00:00");
    }
}

status_err_t time_parse_build_datetime(const char *date_str, const char *time_str, time_t *out_time)
{
    if (date_str == NULL || time_str == NULL || out_time == NULL) {
        return STATUS_ERR_INVALID_ARG;
    }

    static const char *months[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };

    char mon_str[4] = {0};
    int day = 0;
    int year = 0;
    int hour = 0;
    int min = 0;
    int sec = 0;

    if (sscanf(date_str, "%3s %d %d", mon_str, &day, &year) != 3) {
        return STATUS_ERR_INVALID_ARG;
    }
    if (sscanf(time_str, "%d:%d:%d", &hour, &min, &sec) != 3) {
        return STATUS_ERR_INVALID_ARG;
    }

    int month = -1;
    for (int i = 0; i < 12; i++) {
        if (strncmp(mon_str, months[i], 3) == 0) {
            month = i;
            break;
        }
    }
    if (month < 0 || year < 2000) {
        return STATUS_ERR_INVALID_ARG;
    }

    struct tm tm_val;
    memset(&tm_val, 0, sizeof(tm_val));
    tm_val.tm_year = year - 1900;
    tm_val.tm_mon  = month;
    tm_val.tm_mday = day;
    tm_val.tm_hour = hour;
    tm_val.tm_min  = min;
    tm_val.tm_sec  = sec;

    time_t parsed = mktime(&tm_val);
    if (parsed == (time_t)-1) {
        return STATUS_ERR_GENERIC;
    }

    *out_time = parsed;
    return STATUS_OK;
}

uint8_t time_bcd2bin(uint8_t val)
{
    return (uint8_t)((val & 0x0F) + ((val >> 4) * 10));
}

uint8_t time_bin2bcd(uint8_t val)
{
    return (uint8_t)(((val / 10) << 4) | (val % 10));
}
