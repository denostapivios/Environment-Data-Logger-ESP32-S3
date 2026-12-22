#ifndef TELEMETRY_FORMATTER_H
#define TELEMETRY_FORMATTER_H

#include "log_entry.h"
#include "common_types.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Format LogEntry into standard UART telemetry string
 * Output format: "[HH:MM:SS] T:23.4 H:48.0% P:1013.2 ERR:0\r\n"
 */
status_err_t telemetry_format_uart(const LogEntry *entry, char *buffer, size_t max_len);

#ifdef __cplusplus
}
#endif

#endif // TELEMETRY_FORMATTER_H
