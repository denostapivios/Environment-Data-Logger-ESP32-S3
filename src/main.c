#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

// BSP
#include "bsp_config.h"
#include "bsp_system.h"
#include "bsp_i2c.h"
#include "bsp_uart.h"
#include "bsp_timer.h"
#include "bsp_watchdog.h"
#include "bsp_rtc_internal.h"

// Drivers
#include "bme280.h"
#include "ds3231.h"
#include "ssd1306.h"

// Application & Services
#include "app_main_logic.h"
#include "time_formatter.h"

static const char *TAG = "MAIN";

// Static device instances
static bme280_dev_t s_bme280_dev;
static ds3231_dev_t s_ds3231_dev;
static ssd1306_dev_t s_ssd1306_dev;

// Interface adapters
static i_sensor_t s_sensor_if;
static i_rtc_t s_rtc_primary_if;
static i_display_t s_display_if;

// Application context
static app_context_t s_app_ctx;

static void logger_task(void *pvParameters)
{
    (void)pvParameters;
    ESP_LOGI(TAG, "Logger task started");

    // Initialize Task Watchdog Timer for this task (5 seconds timeout)
    bsp_watchdog_init(BSP_WDT_TIMEOUT_MS);

    // Initialize 1-second periodic hardware GPTimer signaling this task
    bsp_timer_init(xTaskGetCurrentTaskHandle());
    bsp_timer_start();

    // Execute first initial measurement immediately upon startup
    app_tick_1s(&s_app_ctx);

    while (1) {
        // Wait for 1-second hardware GPTimer ISR notification.
        // If timer stops firing or app_tick_1s hangs (> 5s), TWDT resets the chip.
        if (bsp_timer_wait_event(2000)) {
            app_tick_1s(&s_app_ctx);
        }
    }
}

void app_main(void)
{
    // 1. Initialize UART logger first so console output is cleanly configured
    bsp_uart_init();

    // 2. Initialize system diagnostics (chip info, flash size, reset reason)
    bsp_system_init();

    // 3. Initialize I2C bus and scan connected devices
    bsp_i2c_init();
    bsp_i2c_scan();

    // 4. Initialize device drivers
    i_i2c_bus_t *i2c_bus = bsp_i2c_get_interface();

    // Initialize BME280 sensor (auto-probes 0x76 and 0x77)
    status_err_t err_bme = bme280_init(&s_bme280_dev, i2c_bus, BME280_I2C_ADDR_DEFAULT);
    if (err_bme == STATUS_OK) {
        ESP_LOGI(TAG, "BME280 initialized at 0x%02X (Chip ID: 0x%02X)",
                 s_bme280_dev.dev_addr, s_bme280_dev.chip_id);
    } else {
        ESP_LOGW(TAG, "BME280 init failed (status=%d, chip_id=0x%02X) - check wiring/address",
                 err_bme, s_bme280_dev.chip_id);
    }
    bme280_get_sensor_interface(&s_bme280_dev, &s_sensor_if);

    // Initialize DS3231 RTC
    status_err_t err_rtc = ds3231_init(&s_ds3231_dev, i2c_bus, DS3231_I2C_ADDR);
    if (err_rtc == STATUS_OK) {
        ESP_LOGI(TAG, "DS3231 RTC initialized at 0x%02X", s_ds3231_dev.dev_addr);
    } else {
        ESP_LOGW(TAG, "DS3231 RTC not found (status=%d) - using internal RTC fallback", err_rtc);
    }
    ds3231_get_rtc_interface(&s_ds3231_dev, &s_rtc_primary_if);

    // Initialize Internal RTC fallback
    bsp_rtc_internal_init();
    i_rtc_t *rtc_fallback = bsp_rtc_internal_get_interface();

    // If DS3231 is available, sync it when battery lost power or RTC lags behind build time
    if (err_rtc == STATUS_OK) {
        time_t rtc_time = 0;
        time_t build_time = 0;
        status_err_t read_err = ds3231_get_time(&s_ds3231_dev, &rtc_time);
        bool parse_ok = (time_parse_build_datetime(__DATE__, __TIME__, &build_time) == STATUS_OK);

        if (s_ds3231_dev.lost_power || read_err != STATUS_OK || (parse_ok && (rtc_time + 5 < build_time))) {
            if (parse_ok && ds3231_set_time(&s_ds3231_dev, build_time) == STATUS_OK) {
                rtc_time = build_time;
                read_err = STATUS_OK;
                ESP_LOGI(TAG, "DS3231 time initialized from firmware build timestamp (%s %s)",
                         __DATE__, __TIME__);
            }
        }

        if (read_err == STATUS_OK) {
            bsp_rtc_internal_set_time(rtc_time);
            ESP_LOGI(TAG, "Internal system clock synchronized from DS3231");
        }
    }

    // Initialize SSD1306 OLED display (auto-probes 0x3C and 0x3D)
    status_err_t err_oled = ssd1306_init(&s_ssd1306_dev, i2c_bus, SSD1306_I2C_ADDR_DEFAULT);
    if (err_oled == STATUS_OK) {
        ESP_LOGI(TAG, "SSD1306 OLED initialized at 0x%02X", s_ssd1306_dev.dev_addr);
    } else {
        ESP_LOGW(TAG, "SSD1306 OLED not found (status=%d) - continuing with UART only", err_oled);
    }
    ssd1306_get_display_interface(&s_ssd1306_dev, &s_display_if);

    // 5. Assemble application dependencies (Dependency Injection)
    app_dependencies_t app_deps = {
        .sensor = &s_sensor_if,
        .rtc_primary = &s_rtc_primary_if,
        .rtc_fallback = rtc_fallback,
        .display = &s_display_if,
        .logger = bsp_uart_get_logger_interface(),
        .watchdog = bsp_watchdog_get_interface()
    };

    // 6. Initialize platform-independent application logic
    app_init(&s_app_ctx, &app_deps);

    // 7. Create dedicated FreeRTOS task for periodic logging (stack 4096, priority 5)
    xTaskCreatePinnedToCore(
        logger_task,
        "env_logger",
        4096,
        NULL,
        5,
        NULL,
        1
    );

    ESP_LOGI(TAG, "Application initialization complete");
}
