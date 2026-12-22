#include "bsp_timer.h"
#include "bsp_config.h"
#include "driver/gptimer.h"
#include "esp_log.h"

static const char *TAG = "BSP_TIMER";
static gptimer_handle_t s_timer_handle = NULL;
static TaskHandle_t s_target_task = NULL;

static bool IRAM_ATTR timer_on_alarm_cb(gptimer_handle_t timer, const gptimer_alarm_event_data_t *edata, void *user_ctx)
{
    (void)timer;
    (void)edata;
    BaseType_t high_task_awoken = pdFALSE;
    TaskHandle_t task = (TaskHandle_t)user_ctx;

    if (task != NULL) {
        vTaskNotifyGiveFromISR(task, &high_task_awoken);
    }

    return (high_task_awoken == pdTRUE);
}

status_err_t bsp_timer_init(TaskHandle_t target_task)
{
    s_target_task = target_task;

    gptimer_config_t timer_config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = 1000000, // 1 MHz, 1 tick = 1 us
    };

    esp_err_t err = gptimer_new_timer(&timer_config, &s_timer_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create gptimer: %s", esp_err_to_name(err));
        return STATUS_ERR_GENERIC;
    }

    gptimer_event_callbacks_t cbs = {
        .on_alarm = timer_on_alarm_cb,
    };

    err = gptimer_register_event_callbacks(s_timer_handle, &cbs, s_target_task);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register timer callbacks: %s", esp_err_to_name(err));
        return STATUS_ERR_GENERIC;
    }

    gptimer_alarm_config_t alarm_config = {
        .reload_count = 0,
        .alarm_count = (uint64_t)BSP_TIMER_TICK_SEC * 1000000ULL, // 1 second tick
        .flags.auto_reload_on_alarm = true,
    };

    err = gptimer_set_alarm_action(s_timer_handle, &alarm_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set timer alarm: %s", esp_err_to_name(err));
        return STATUS_ERR_GENERIC;
    }

    err = gptimer_enable(s_timer_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to enable timer: %s", esp_err_to_name(err));
        return STATUS_ERR_GENERIC;
    }

    ESP_LOGI(TAG, "Hardware GPTimer initialized for %d sec periodic notifications", BSP_TIMER_TICK_SEC);
    return STATUS_OK;
}

status_err_t bsp_timer_start(void)
{
    if (s_timer_handle == NULL) {
        return STATUS_ERR_NOT_INITIALIZED;
    }
    esp_err_t err = gptimer_start(s_timer_handle);
    return (err == ESP_OK) ? STATUS_OK : STATUS_ERR_GENERIC;
}

status_err_t bsp_timer_stop(void)
{
    if (s_timer_handle == NULL) {
        return STATUS_ERR_NOT_INITIALIZED;
    }
    esp_err_t err = gptimer_stop(s_timer_handle);
    return (err == ESP_OK) ? STATUS_OK : STATUS_ERR_GENERIC;
}

bool bsp_timer_wait_event(uint32_t timeout_ms)
{
    uint32_t notify_val = ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(timeout_ms));
    return (notify_val > 0);
}
