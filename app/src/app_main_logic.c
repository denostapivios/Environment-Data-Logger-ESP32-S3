#include "app_main_logic.h"
#include "display_manager.h"
#include "telemetry_formatter.h"
#include <string.h>

status_err_t app_init(app_context_t *ctx, const app_dependencies_t *deps)
{
    if (ctx == NULL || deps == NULL) {
        return STATUS_ERR_INVALID_ARG;
    }

    memset(ctx, 0, sizeof(app_context_t));
    ctx->deps = *deps;
    ctx->error_count = 0;
    ctx->last_valid_temp = 0.0f;
    ctx->last_valid_hum = 0.0f;
    ctx->last_valid_press = 0.0f;

    // Initialize display manager
    if (ctx->deps.display != NULL) {
        display_manager_init(ctx->deps.display);
    }

    // Initialize sensor
    if (ctx->deps.sensor != NULL && ctx->deps.sensor->init != NULL) {
        if (ctx->deps.sensor->init(ctx->deps.sensor->user_data) != STATUS_OK) {
            ctx->error_count++;
        }
    }

    // Initialize primary RTC
    if (ctx->deps.rtc_primary != NULL && ctx->deps.rtc_primary->init != NULL) {
        if (ctx->deps.rtc_primary->init(ctx->deps.rtc_primary->user_data) != STATUS_OK) {
            ctx->error_count++;
        }
    }

    // Initialize fallback RTC
    if (ctx->deps.rtc_fallback != NULL && ctx->deps.rtc_fallback->init != NULL) {
        ctx->deps.rtc_fallback->init(ctx->deps.rtc_fallback->user_data);
    }

    // Initialize logger
    if (ctx->deps.logger != NULL && ctx->deps.logger->init != NULL) {
        ctx->deps.logger->init(ctx->deps.logger->user_data);
    }

    return STATUS_OK;
}

static time_t read_current_time(app_context_t *ctx, bool count_error)
{
    time_t current_time = 0;
    bool time_valid = false;

    if (ctx->deps.rtc_primary != NULL && ctx->deps.rtc_primary->get_time != NULL) {
        if (ctx->deps.rtc_primary->get_time(ctx->deps.rtc_primary->user_data, &current_time) == STATUS_OK) {
            time_valid = true;
        }
    }

    if (!time_valid) {
        if (count_error) {
            ctx->error_count++;
        }
        if (ctx->deps.rtc_fallback != NULL && ctx->deps.rtc_fallback->get_time != NULL) {
            ctx->deps.rtc_fallback->get_time(ctx->deps.rtc_fallback->user_data, &current_time);
        }
    }

    return current_time;
}

void app_step(app_context_t *ctx)
{
    if (ctx == NULL) {
        return;
    }

    // 1. Obtain current timestamp from primary RTC or fallback
    time_t current_time = read_current_time(ctx, true);

    // 2. Read environmental sensor
    float temp = 0.0f;
    float hum = 0.0f;
    float press = 0.0f;
    bool sensor_valid = false;

    if (ctx->deps.sensor != NULL && ctx->deps.sensor->read != NULL) {
        if (ctx->deps.sensor->read(ctx->deps.sensor->user_data, &temp, &hum, &press) == STATUS_OK) {
            sensor_valid = true;
            ctx->last_valid_temp = temp;
            ctx->last_valid_hum = hum;
            ctx->last_valid_press = press;
        } else {
            ctx->error_count++;
        }
    }

    if (!sensor_valid) {
        temp = ctx->last_valid_temp;
        hum = ctx->last_valid_hum;
        press = ctx->last_valid_press;
    }

    // 3. Assemble unified LogEntry
    LogEntry entry;
    entry.timestamp = current_time;
    entry.temperature = temp;
    entry.humidity = hum;
    entry.pressure = press;
    entry.error_count = ctx->error_count;

    ctx->last_entry = entry;
    ctx->has_entry = true;

    // 4. Output to UART Logger
    if (ctx->deps.logger != NULL && ctx->deps.logger->log != NULL) {
        char uart_buf[64];
        if (telemetry_format_uart(&entry, uart_buf, sizeof(uart_buf)) == STATUS_OK) {
            ctx->deps.logger->log(ctx->deps.logger->user_data, uart_buf);
        }
    }

    // 5. Update OLED Display with the exact same LogEntry
    display_update(&entry);

    // 6. Feed Watchdog
    if (ctx->deps.watchdog != NULL && ctx->deps.watchdog->feed != NULL) {
        ctx->deps.watchdog->feed(ctx->deps.watchdog->user_data);
    }
}

void app_tick_1s(app_context_t *ctx)
{
    if (ctx == NULL) {
        return;
    }

    if (!ctx->has_entry) {
        app_step(ctx);
        ctx->tick_counter = 0;
        return;
    }

    ctx->tick_counter++;
    if (ctx->tick_counter >= APP_MEASURE_PERIOD_SEC) {
        ctx->tick_counter = 0;
        app_step(ctx);
        return;
    }

    // Intermediate seconds (1..4): refresh only displayed clock without re-reading sensor or UART logging
    ctx->last_entry.timestamp = read_current_time(ctx, false);
    display_update(&ctx->last_entry);

    if (ctx->deps.watchdog != NULL && ctx->deps.watchdog->feed != NULL) {
        ctx->deps.watchdog->feed(ctx->deps.watchdog->user_data);
    }
}
