#include "bsp_system.h"
#include "bsp_watchdog.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_log.h"

static const char *TAG = "BSP_SYSTEM";

void bsp_system_init(void)
{
    ESP_LOGI(TAG, "===============================================");
    ESP_LOGI(TAG, "ESP32-S3 Environment Data Logger Initializing");
    ESP_LOGI(TAG, "Target: ESP32-S3-DevKitC-1-N16R8V");
    ESP_LOGI(TAG, "===============================================");

    // Log chip information
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    ESP_LOGI(TAG, "Silicon: ESP32-S3 revision %d, %d CPU cores, Features: %s%s",
             chip_info.revision,
             chip_info.cores,
             (chip_info.features & CHIP_FEATURE_WIFI_BGN) ? "WiFi " : "",
             (chip_info.features & CHIP_FEATURE_BT) ? "BT " : "");

    // Log flash memory size
    uint32_t flash_size = 0;
    if (esp_flash_get_size(NULL, &flash_size) == ESP_OK) {
        ESP_LOGI(TAG, "Flash size: %lu MB", (unsigned long)(flash_size / (1024 * 1024)));
    }

    // Log reset reason
    bsp_watchdog_log_reset_reason();
}
