#include "bsp_watchdog.h"
#include "esp_task_wdt.h"
#include "esp_system.h"
#include "esp_log.h"

static const char *TAG = "BSP_WDT";
static bool s_wdt_initialized = false;

void bsp_watchdog_log_reset_reason(void)
{
    esp_reset_reason_t reason = esp_reset_reason();
    const char *reason_str = "UNKNOWN";

    switch (reason) {
        case ESP_RST_POWERON:   reason_str = "Power-on event"; break;
        case ESP_RST_EXT:       reason_str = "External pin reset"; break;
        case ESP_RST_SW:        reason_str = "Software reset via esp_restart"; break;
        case ESP_RST_PANIC:     reason_str = "Software exception / panic"; break;
        case ESP_RST_INT_WDT:   reason_str = "Interrupt watchdog reset"; break;
        case ESP_RST_TASK_WDT:  reason_str = "Task watchdog reset (TWDT timeout)"; break;
        case ESP_RST_WDT:       reason_str = "Other hardware watchdog reset"; break;
        case ESP_RST_DEEPSLEEP: reason_str = "Reset after exiting deep sleep"; break;
        case ESP_RST_BROWNOUT:  reason_str = "Brownout reset (software or hardware)"; break;
        case ESP_RST_SDIO:      reason_str = "Reset over SDIO"; break;
        default: break;
    }

    ESP_LOGI(TAG, "Last Reset Reason: [%d] %s", (int)reason, reason_str);
}

status_err_t bsp_watchdog_init(uint32_t timeout_ms)
{
    esp_task_wdt_config_t twdt_config = {
        .timeout_ms = timeout_ms,
        .idle_core_mask = 0,
        .trigger_panic = true,
    };

    esp_err_t err = esp_task_wdt_init(&twdt_config);
    if (err == ESP_ERR_INVALID_STATE) {
        // TWDT was already initialized at boot by ESP-IDF; reconfigure it to our parameters
        err = esp_task_wdt_reconfigure(&twdt_config);
    }

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure Task Watchdog: %s", esp_err_to_name(err));
        return STATUS_ERR_GENERIC;
    }

    err = esp_task_wdt_add(NULL); // Add current calling task
    if (err != ESP_OK && err != ESP_ERR_INVALID_ARG) {
        ESP_LOGE(TAG, "Failed to add task to TWDT: %s", esp_err_to_name(err));
        return STATUS_ERR_GENERIC;
    }

    s_wdt_initialized = true;
    ESP_LOGI(TAG, "Task Watchdog Timer configured with %lu ms timeout", (unsigned long)timeout_ms);
    return STATUS_OK;
}

status_err_t bsp_watchdog_feed(void)
{
    if (!s_wdt_initialized) {
        return STATUS_ERR_NOT_INITIALIZED;
    }
    esp_err_t err = esp_task_wdt_reset();
    return (err == ESP_OK) ? STATUS_OK : STATUS_ERR_GENERIC;
}

static status_err_t wdt_if_init(void *context, uint32_t timeout_ms)
{
    (void)context;
    return bsp_watchdog_init(timeout_ms);
}

static status_err_t wdt_if_feed(void *context)
{
    (void)context;
    return bsp_watchdog_feed();
}

static i_watchdog_t s_bsp_wdt_interface = {
    .init = wdt_if_init,
    .feed = wdt_if_feed,
    .user_data = NULL
};

i_watchdog_t *bsp_watchdog_get_interface(void)
{
    return &s_bsp_wdt_interface;
}
