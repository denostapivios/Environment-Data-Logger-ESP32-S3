#include "telemetry_formatter.h"
#include "time_formatter.h"
#include <stdio.h>

status_err_t telemetry_format_uart(const LogEntry *entry, char *buffer, size_t max_len)
{
    if (entry == NULL || buffer == NULL || max_len < 48) {
        return STATUS_ERR_INVALID_ARG;
    }

    char time_str[10];
    time_format_hms(entry->timestamp, time_str, sizeof(time_str));

    // [HH:MM:SS] T:23.4 H:48.0% P:1013.2 ERR:0\r\n
    int written = snprintf(buffer, max_len,
                           "[%s] T:%.1f H:%.1f%% P:%.1f ERR:%d\r\n",
                           time_str,
                           (double)entry->temperature,
                           (double)entry->humidity,
                           (double)entry->pressure,
                           entry->error_count);

    if (written < 0 || (size_t)written >= max_len) {
        return STATUS_ERR_GENERIC;
    }

    return STATUS_OK;
}
