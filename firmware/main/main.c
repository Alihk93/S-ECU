/*
 * S-ECU — OBD-II multi-protocol diagnostic interface (ESP32-S3-WROOM-1 N16R8)
 *
 * M0: boot banner only. It proves the toolchain, the target, and the
 * flash + PSRAM config. Expect "flash 16 MB, PSRAM 8 MB" on a real N16R8.
 */
#include <inttypes.h>
#include "esp_err.h"
#include "esp_log.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_psram.h"
#include "esp_app_desc.h"

static const char *TAG = "s-ecu";

void app_main(void)
{
    const esp_app_desc_t *app = esp_app_get_description();
    esp_chip_info_t chip;
    uint32_t flash_bytes = 0;

    esp_chip_info(&chip);
    ESP_ERROR_CHECK(esp_flash_get_size(NULL, &flash_bytes));

    ESP_LOGI(TAG, "S-ECU OBD-II interface, fw %s, IDF %s", app->version, app->idf_ver);
    ESP_LOGI(TAG, "ESP32-S3 rev v%d.%d, %d cores, flash %" PRIu32 " MB, PSRAM %u MB",
             chip.revision / 100, chip.revision % 100, chip.cores,
             flash_bytes / (1024 * 1024),
             (unsigned)(esp_psram_get_size() / (1024 * 1024)));
}
