#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_nimble_hci.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_gap.h"
#include "host/ble_uuid.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "store/config/ble_store_config.h"
#include "store/util/ble_store_util.h"

static const char *TAG = "VORTEX_SCAN";
static uint8_t own_addr_type;

static void print_uuid(const ble_uuid_t *uuid)
{
    char buf[BLE_UUID_STR_LEN];
    ble_uuid_to_str(uuid, buf);
    printf("%s", buf);
}

static int scan_cb(struct ble_gap_event *event, void *arg)
{
    if (event->type == BLE_GAP_EVENT_DISC) {
        const struct ble_gap_disc_desc *d = &event->disc;
        struct ble_hs_adv_fields fields;
        memset(&fields, 0, sizeof(fields));
        int rc = ble_hs_adv_parse_fields(&fields, d->data, d->length_data);

        printf("\n--- BLE advertisement ---\n");
        printf("Address: ");
        for (int i = 5; i >= 0; --i) printf("%02X", d->addr.val[i]);
        printf("  type=%u  RSSI=%d dBm\n", d->addr.type, d->rssi);

        if (rc == 0 && fields.name && fields.name_len) {
            printf("Name: %.*s%s\n", (int)fields.name_len, fields.name,
                   fields.name_is_complete ? " (complete)" : " (short)");
        } else {
            printf("Name: <not advertised>\n");
        }

        if (rc == 0 && fields.num_uuids16) {
            printf("16-bit service UUIDs: ");
            for (int i = 0; i < fields.num_uuids16; ++i) {
                printf("%04X ", fields.uuids16[i].value);
            }
            printf("\n");
        }
        if (rc == 0 && fields.num_uuids32) {
            printf("32-bit service UUIDs: ");
            for (int i = 0; i < fields.num_uuids32; ++i) {
                printf("%08" PRIX32 " ", fields.uuids32[i].value);
            }
            printf("\n");
        }
        if (rc == 0 && fields.num_uuids128) {
            printf("128-bit service UUIDs: ");
            for (int i = 0; i < fields.num_uuids128; ++i) {
                print_uuid((const ble_uuid_t *)&fields.uuids128[i]);
                printf(" ");
            }
            printf("\n");
        }
        printf("Raw advertisement bytes (%u): ", d->length_data);
        for (int i = 0; i < d->length_data; ++i) printf("%02X ", d->data[i]);
        printf("\n");
        return 0; // Continue scanning
    }

    if (event->type == BLE_GAP_EVENT_DISC_COMPLETE) {
        ESP_LOGI(TAG, "Scan complete; restarting");
        struct ble_gap_disc_params params = {0};
        params.passive = 1;
        params.itvl = 0x50;
        params.window = 0x30;
        params.filter_duplicates = 0;
        int rc = ble_gap_disc(own_addr_type, BLE_HS_FOREVER, &params, scan_cb, NULL);
        if (rc != 0) ESP_LOGE(TAG, "Restart scan failed: %d", rc);
    }
    return 0;
}

static void start_scan(void)
{
    struct ble_gap_disc_params params = {0};
    params.passive = 1;              // Listen only; don't connect or request scan response
    params.itvl = 0x50;
    params.window = 0x30;
    params.filter_duplicates = 0;    // Repeated packets help reveal changing advertisements
    int rc = ble_gap_disc(own_addr_type, BLE_HS_FOREVER, &params, scan_cb, NULL);
    if (rc != 0) ESP_LOGE(TAG, "Scan start failed: %d", rc);
}

static void on_sync(void)
{
    int rc = ble_hs_id_infer_auto(0, &own_addr_type);
    if (rc != 0) {
        ESP_LOGE(TAG, "Address inference failed: %d", rc);
        return;
    }
    ESP_LOGI(TAG, "BLE host synced; starting passive scan");
    start_scan();
}

static void nimble_host_task(void *param)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_nimble_hci_init());
    nimble_port_init();

    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.reset_cb = NULL;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
    ble_store_config_init();

    ble_svc_gap_init();
    ble_svc_gatt_init();
    ble_svc_gap_device_name_set("Vortex BLE Logger");

    ESP_LOGI(TAG, "Starting BLE scanner. Power on the Vortex console nearby.");
    nimble_port_freertos_init(nimble_host_task);
}
