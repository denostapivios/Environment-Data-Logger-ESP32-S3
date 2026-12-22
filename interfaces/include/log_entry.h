#ifndef LOG_ENTRY_H
#define LOG_ENTRY_H

#include <time.h>
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Shared platform-independent telemetry log record
 */
typedef struct {
    time_t timestamp;
    float temperature;
    float humidity;
    float pressure;
    int error_count;
} LogEntry;

#endif // LOG_ENTRY_H
