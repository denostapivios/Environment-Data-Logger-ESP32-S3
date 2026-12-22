#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Standardized status codes across all layers
 */
typedef enum {
    STATUS_OK = 0,
    STATUS_ERR_GENERIC = -1,
    STATUS_ERR_TIMEOUT = -2,
    STATUS_ERR_NOT_FOUND = -3,
    STATUS_ERR_IO = -4,
    STATUS_ERR_INVALID_ARG = -5,
    STATUS_ERR_NOT_INITIALIZED = -6,
    STATUS_ERR_BUS_BUSY = -7
} status_err_t;

#endif // COMMON_TYPES_H
