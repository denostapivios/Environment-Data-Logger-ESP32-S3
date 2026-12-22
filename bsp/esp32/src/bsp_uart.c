#include "bsp_uart.h"
#include "bsp_config.h"
#include "driver/uart.h"
#include "driver/uart_vfs.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>

static const char *TAG = "BSP_UART";
static bool s_uart_initialized = false;

status_err_t bsp_uart_init(void)
{
    if (s_uart_initialized) {
        return STATUS_OK;
    }

    // Drain any buffered startup output before reconfiguring UART0
    fflush(stdout);
    uart_wait_tx_idle_polling(BSP_UART_PORT);

    uart_config_t uart_config = {
        .baud_rate = BSP_UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    esp_err_t err = uart_param_config(BSP_UART_PORT, &uart_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "UART param config failed: %s", esp_err_to_name(err));
        return STATUS_ERR_IO;
    }

    err = uart_set_pin(BSP_UART_PORT, BSP_UART_TX_GPIO, BSP_UART_RX_GPIO, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "UART set pin failed: %s", esp_err_to_name(err));
        return STATUS_ERR_IO;
    }

    // Install driver with Tx/Rx ring buffers and bind VFS console to the driver
    err = uart_driver_install(BSP_UART_PORT, 256, 256, 0, NULL, 0);
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "UART driver install failed: %s", esp_err_to_name(err));
        return STATUS_ERR_IO;
    }

    uart_vfs_dev_use_driver(BSP_UART_PORT);

    s_uart_initialized = true;
    ESP_LOGI(TAG, "UART initialized on TX=GPIO%d at %d baud (8N1)", BSP_UART_TX_GPIO, BSP_UART_BAUD_RATE);
    return STATUS_OK;
}

status_err_t bsp_uart_log(const char *message)
{
    if (!s_uart_initialized || message == NULL) {
        return STATUS_ERR_NOT_INITIALIZED;
    }

    // Write via stdout VFS so output is sent to BOTH primary UART0 (GPIO43)
    // and secondary USB-Serial/JTAG console on ESP32-S3-DevKitC-1
    if (fputs(message, stdout) == EOF) {
        return STATUS_ERR_IO;
    }
    fflush(stdout);
    return STATUS_OK;
}

static status_err_t uart_logger_init(void *context)
{
    (void)context;
    return bsp_uart_init();
}

static status_err_t uart_logger_log(void *context, const char *message)
{
    (void)context;
    return bsp_uart_log(message);
}

static i_logger_t s_bsp_uart_interface = {
    .init = uart_logger_init,
    .log = uart_logger_log,
    .user_data = NULL
};

i_logger_t *bsp_uart_get_logger_interface(void)
{
    return &s_bsp_uart_interface;
}
