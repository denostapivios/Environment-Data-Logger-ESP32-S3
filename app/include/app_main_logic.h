#ifndef APP_MAIN_LOGIC_H
#define APP_MAIN_LOGIC_H

#include "i_sensor.h"
#include "i_rtc.h"
#include "i_display.h"
#include "i_logger.h"
#include "i_watchdog.h"
#include "log_entry.h"

#ifdef __cplusplus
extern "C" {
#endif

#define APP_MEASURE_PERIOD_SEC 5

typedef struct {
    i_sensor_t *sensor;
    i_rtc_t *rtc_primary;
    i_rtc_t *rtc_fallback;
    i_display_t *display;
    i_logger_t *logger;
    i_watchdog_t *watchdog;
} app_dependencies_t;

typedef struct {
    app_dependencies_t deps;
    int error_count;
    float last_valid_temp;
    float last_valid_hum;
    float last_valid_press;
    LogEntry last_entry;
    uint32_t tick_counter;
    bool has_entry;
} app_context_t;

/**
 * @brief Initialize application context with provided hardware dependencies
 */
status_err_t app_init(app_context_t *ctx, const app_dependencies_t *deps);

/**
 * @brief Execute a single measurement and reporting cycle
 * Called periodically (every 5 seconds)
 */
void app_step(app_context_t *ctx);

/**
 * @brief Handle 1-second hardware timer tick
 * Updates displayed clock every second and triggers full measurement/UART log every 5 seconds
 */
void app_tick_1s(app_context_t *ctx);

#ifdef __cplusplus
}
#endif

#endif // APP_MAIN_LOGIC_H
