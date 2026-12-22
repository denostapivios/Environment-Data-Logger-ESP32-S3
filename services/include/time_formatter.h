#ifndef TIME_FORMATTER_H
#define TIME_FORMATTER_H

#include <time.h>
#include <stdint.h>
#include <stddef.h>
#include "common_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Format time_t into HH:MM:SS string
 * @param raw_time Unix timestamp
 * @param buffer Output char buffer
 * @param max_len Buffer size (must be at least 9 bytes)
 */
void time_format_hms(time_t raw_time, char *buffer, size_t max_len);

/**
 * @brief Parse compiler __DATE__ ("Mmm DD YYYY") and __TIME__ ("HH:MM:SS") into time_t
 */
status_err_t time_parse_build_datetime(const char *date_str, const char *time_str, time_t *out_time);

/**
 * @brief Convert BCD byte to binary decimal
 */
uint8_t time_bcd2bin(uint8_t val);

/**
 * @brief Convert binary decimal to BCD byte
 */
uint8_t time_bin2bcd(uint8_t val);

#ifdef __cplusplus
}
#endif

#endif // TIME_FORMATTER_H
