#include "bsp_i2c.h"
#include "bsp_config.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "rom/ets_sys.h"
#include <string.h>

static const char *TAG = "BSP_I2C";

static i2c_master_bus_handle_t s_bus_handle = NULL;
static i2c_master_dev_handle_t s_dev_handles[128] = { NULL };
static SemaphoreHandle_t s_i2c_mutex = NULL;
static uint32_t s_i2c_error_count = 0;

static i2c_master_dev_handle_t get_or_create_device(uint8_t dev_addr)
{
    if (dev_addr >= 128 || s_bus_handle == NULL) {
        return NULL;
    }

    if (s_dev_handles[dev_addr] != NULL) {
        return s_dev_handles[dev_addr];
    }

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = dev_addr,
        .scl_speed_hz = BSP_I2C_FREQ_HZ
    };

    i2c_master_dev_handle_t dev_handle = NULL;
    esp_err_t err = i2c_master_bus_add_device(s_bus_handle, &dev_cfg, &dev_handle);
    if (err == ESP_OK) {
        s_dev_handles[dev_addr] = dev_handle;
        return dev_handle;
    }

    ESP_LOGE(TAG, "Failed to add I2C device 0x%02X: %s", dev_addr, esp_err_to_name(err));
    return NULL;
}

static void clear_device_handles(void)
{
    for (int i = 0; i < 128; i++) {
        if (s_dev_handles[i] != NULL) {
            i2c_master_bus_rm_device(s_dev_handles[i]);
            s_dev_handles[i] = NULL;
        }
    }
}

status_err_t bsp_i2c_init(void)
{
    if (s_i2c_mutex == NULL) {
        s_i2c_mutex = xSemaphoreCreateMutex();
        if (s_i2c_mutex == NULL) {
            ESP_LOGE(TAG, "Failed to create I2C mutex");
            return STATUS_ERR_GENERIC;
        }
    }

    if (xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
        return STATUS_ERR_BUS_BUSY;
    }

    if (s_bus_handle != NULL) {
        clear_device_handles();
        i2c_del_master_bus(s_bus_handle);
        s_bus_handle = NULL;
    }

    i2c_master_bus_config_t bus_config = {
        .i2c_port = BSP_I2C_PORT,
        .sda_io_num = BSP_I2C_SDA_GPIO,
        .scl_io_num = BSP_I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    esp_err_t err = i2c_new_master_bus(&bus_config, &s_bus_handle);
    xSemaphoreGive(s_i2c_mutex);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C bus init failed: %s", esp_err_to_name(err));
        return STATUS_ERR_IO;
    }

    ESP_LOGI(TAG, "I2C initialized: SDA=GPIO%d, SCL=GPIO%d, %d Hz",
             BSP_I2C_SDA_GPIO, BSP_I2C_SCL_GPIO, BSP_I2C_FREQ_HZ);
    return STATUS_OK;
}

static status_err_t bsp_i2c_recover(void *context)
{
    (void)context;
    ESP_LOGW(TAG, "Performing I2C Bus Recovery sequence...");

    if (s_i2c_mutex != NULL) {
        xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(1000));
    }

    // 1. Delete bus driver to free GPIOs
    if (s_bus_handle != NULL) {
        clear_device_handles();
        i2c_del_master_bus(s_bus_handle);
        s_bus_handle = NULL;
    }

    // 2. Configure SCL and SDA as GPIO open-drain / output
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BSP_I2C_SCL_GPIO) | (1ULL << BSP_I2C_SDA_GPIO),
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);

    // Set SDA high
    gpio_set_level(BSP_I2C_SDA_GPIO, 1);
    ets_delay_us(5);

    // Clock SCL 9 times to release any stuck slave holding SDA low
    for (int i = 0; i < 9; i++) {
        gpio_set_level(BSP_I2C_SCL_GPIO, 0);
        ets_delay_us(5);
        gpio_set_level(BSP_I2C_SCL_GPIO, 1);
        ets_delay_us(5);
    }

    // Generate STOP condition: SDA goes low while SCL is low, then SCL goes high, then SDA goes high
    gpio_set_level(BSP_I2C_SDA_GPIO, 0);
    ets_delay_us(5);
    gpio_set_level(BSP_I2C_SCL_GPIO, 1);
    ets_delay_us(5);
    gpio_set_level(BSP_I2C_SDA_GPIO, 1);
    ets_delay_us(5);

    // 3. Reinitialize I2C bus master
    i2c_master_bus_config_t bus_config = {
        .i2c_port = BSP_I2C_PORT,
        .sda_io_num = BSP_I2C_SDA_GPIO,
        .scl_io_num = BSP_I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    esp_err_t err = i2c_new_master_bus(&bus_config, &s_bus_handle);

    if (s_i2c_mutex != NULL) {
        xSemaphoreGive(s_i2c_mutex);
    }

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "I2C Bus Recovery completed successfully");
        return STATUS_OK;
    } else {
        ESP_LOGE(TAG, "I2C Bus Recovery failed: %s", esp_err_to_name(err));
        return STATUS_ERR_IO;
    }
}

static status_err_t bsp_i2c_read(void *context, uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, size_t len)
{
    (void)context;
    if (data == NULL || len == 0) {
        return STATUS_ERR_INVALID_ARG;
    }

    if (xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(500)) != pdTRUE) {
        return STATUS_ERR_BUS_BUSY;
    }

    i2c_master_dev_handle_t dev = get_or_create_device(dev_addr);
    if (dev == NULL) {
        xSemaphoreGive(s_i2c_mutex);
        return STATUS_ERR_NOT_FOUND;
    }

    esp_err_t err = ESP_FAIL;
    for (int retry = 0; retry < BSP_I2C_MAX_RETRIES; retry++) {
        err = i2c_master_transmit_receive(dev, &reg_addr, 1, data, len, 100);
        if (err == ESP_OK) {
            xSemaphoreGive(s_i2c_mutex);
            return STATUS_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    s_i2c_error_count++;
    ESP_LOGW(TAG, "I2C read reg 0x%02X from 0x%02X failed after %d retries: %s",
             reg_addr, dev_addr, BSP_I2C_MAX_RETRIES, esp_err_to_name(err));

    xSemaphoreGive(s_i2c_mutex);
    if (err == ESP_ERR_TIMEOUT) {
        bsp_i2c_recover(NULL);
    }
    return STATUS_ERR_IO;
}

static status_err_t bsp_i2c_write(void *context, uint8_t dev_addr, uint8_t reg_addr, const uint8_t *data, size_t len)
{
    (void)context;
    if (data == NULL && len > 0) {
        return STATUS_ERR_INVALID_ARG;
    }

    if (xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(500)) != pdTRUE) {
        return STATUS_ERR_BUS_BUSY;
    }

    i2c_master_dev_handle_t dev = get_or_create_device(dev_addr);
    if (dev == NULL) {
        xSemaphoreGive(s_i2c_mutex);
        return STATUS_ERR_NOT_FOUND;
    }

    uint8_t tx_buf[len + 1];
    tx_buf[0] = reg_addr;
    if (len > 0) {
        memcpy(&tx_buf[1], data, len);
    }

    esp_err_t err = ESP_FAIL;
    for (int retry = 0; retry < BSP_I2C_MAX_RETRIES; retry++) {
        err = i2c_master_transmit(dev, tx_buf, len + 1, 100);
        if (err == ESP_OK) {
            xSemaphoreGive(s_i2c_mutex);
            return STATUS_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    s_i2c_error_count++;
    ESP_LOGW(TAG, "I2C write reg 0x%02X to 0x%02X failed after %d retries: %s",
             reg_addr, dev_addr, BSP_I2C_MAX_RETRIES, esp_err_to_name(err));

    xSemaphoreGive(s_i2c_mutex);
    return STATUS_ERR_IO;
}

static status_err_t bsp_i2c_write_raw(void *context, uint8_t dev_addr, const uint8_t *data, size_t len)
{
    (void)context;
    if (data == NULL || len == 0) {
        return STATUS_ERR_INVALID_ARG;
    }

    if (xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(500)) != pdTRUE) {
        return STATUS_ERR_BUS_BUSY;
    }

    i2c_master_dev_handle_t dev = get_or_create_device(dev_addr);
    if (dev == NULL) {
        xSemaphoreGive(s_i2c_mutex);
        return STATUS_ERR_NOT_FOUND;
    }

    esp_err_t err = ESP_FAIL;
    for (int retry = 0; retry < BSP_I2C_MAX_RETRIES; retry++) {
        err = i2c_master_transmit(dev, data, len, 100);
        if (err == ESP_OK) {
            xSemaphoreGive(s_i2c_mutex);
            return STATUS_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    s_i2c_error_count++;
    xSemaphoreGive(s_i2c_mutex);
    return STATUS_ERR_IO;
}

static status_err_t bsp_i2c_probe(void *context, uint8_t dev_addr)
{
    (void)context;
    if (s_bus_handle == NULL) {
        return STATUS_ERR_NOT_INITIALIZED;
    }

    if (xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(500)) != pdTRUE) {
        return STATUS_ERR_BUS_BUSY;
    }

    esp_err_t err = i2c_master_probe(s_bus_handle, dev_addr, 100);
    xSemaphoreGive(s_i2c_mutex);

    return (err == ESP_OK) ? STATUS_OK : STATUS_ERR_NOT_FOUND;
}

static i_i2c_bus_t s_bsp_i2c_interface = {
    .read = bsp_i2c_read,
    .write = bsp_i2c_write,
    .write_raw = bsp_i2c_write_raw,
    .probe = bsp_i2c_probe,
    .recover = bsp_i2c_recover,
    .user_data = NULL
};

i_i2c_bus_t *bsp_i2c_get_interface(void)
{
    return &s_bsp_i2c_interface;
}

uint32_t bsp_i2c_get_error_count(void)
{
    return s_i2c_error_count;
}

void bsp_i2c_scan(void)
{
    if (s_bus_handle == NULL || s_i2c_mutex == NULL) {
        return;
    }

    ESP_LOGI(TAG, "Scanning I2C bus (SDA=GPIO%d, SCL=GPIO%d)...", BSP_I2C_SDA_GPIO, BSP_I2C_SCL_GPIO);
    int found = 0;

    for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
        if (xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
            esp_err_t err = i2c_master_probe(s_bus_handle, addr, 50);
            xSemaphoreGive(s_i2c_mutex);
            if (err == ESP_OK) {
                ESP_LOGI(TAG, "  -> Found I2C device at address 0x%02X", addr);
                found++;
            }
        }
    }

    if (found == 0) {
        ESP_LOGW(TAG, "  -> No I2C devices found on bus!");
    } else {
        ESP_LOGI(TAG, "I2C scan complete: %d device(s) detected", found);
    }
}
