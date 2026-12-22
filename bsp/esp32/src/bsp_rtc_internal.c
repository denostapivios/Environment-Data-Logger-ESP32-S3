#include "bsp_rtc_internal.h"
#include <sys/time.h>
#include "esp_log.h"

static const char *TAG = "BSP_RTC_INT";

status_err_t bsp_rtc_internal_init(void)
{
    ESP_LOGI(TAG, "Internal RTC fallback initialized");
    return STATUS_OK;
}

status_err_t bsp_rtc_internal_get_time(time_t *out_time)
{
    if (out_time == NULL) {
        return STATUS_ERR_INVALID_ARG;
    }
    *out_time = time(NULL);
    return STATUS_OK;
}

status_err_t bsp_rtc_internal_set_time(time_t in_time)
{
    struct timeval tv = {
        .tv_sec = in_time,
        .tv_usec = 0
    };
    if (settimeofday(&tv, NULL) == 0) {
        return STATUS_OK;
    }
    return STATUS_ERR_GENERIC;
}

static status_err_t int_rtc_init(void *context)
{
    (void)context;
    return bsp_rtc_internal_init();
}

static status_err_t int_rtc_get_time(void *context, time_t *out_time)
{
    (void)context;
    return bsp_rtc_internal_get_time(out_time);
}

static status_err_t int_rtc_set_time(void *context, time_t in_time)
{
    (void)context;
    return bsp_rtc_internal_set_time(in_time);
}

static bool int_rtc_is_available(void *context)
{
    (void)context;
    return true; // internal RTC is always available
}

static i_rtc_t s_bsp_rtc_internal_interface = {
    .init = int_rtc_init,
    .get_time = int_rtc_get_time,
    .set_time = int_rtc_set_time,
    .is_available = int_rtc_is_available,
    .user_data = NULL
};

i_rtc_t *bsp_rtc_internal_get_interface(void)
{
    return &s_bsp_rtc_internal_interface;
}
