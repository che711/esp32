#include "ble.h"

#include <cstdio>
#include <cstring>

#include "esp_log.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"

static const char *TAG = "ble";
static const char *BLE_DEVICE_NAME = "devesp32";

static uint8_t s_own_addr_type;

static void ble_advertise(void);

// Печатаем имя устройства, если оно есть в рекламном пакете.
static void log_disc(const struct ble_gap_disc_desc *disc)
{
    struct ble_hs_adv_fields fields;
    char name[32] = "";

    if (ble_hs_adv_parse_fields(&fields, disc->data, disc->length_data) == 0 &&
        fields.name != nullptr && fields.name_len > 0) {
        size_t n = fields.name_len < sizeof(name) - 1 ? fields.name_len : sizeof(name) - 1;
        memcpy(name, fields.name, n);
        name[n] = '\0';
    }

    const uint8_t *a = disc->addr.val;  // NimBLE хранит адрес в обратном порядке
    ESP_LOGI(TAG, "устройство %02x:%02x:%02x:%02x:%02x:%02x  %4d dBm  %s",
             a[5], a[4], a[3], a[2], a[1], a[0], disc->rssi, name);
}

static int ble_gap_event(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_DISC:
        log_disc(&event->disc);
        break;

    case BLE_GAP_EVENT_CONNECT:
        ESP_LOGI(TAG, "подключение %s", event->connect.status == 0 ? "установлено" : "не удалось");
        if (event->connect.status != 0) {
            ble_advertise();
        }
        break;

    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGI(TAG, "отключение, снова уходим в рекламу");
        ble_advertise();
        break;

    case BLE_GAP_EVENT_ADV_COMPLETE:
        ble_advertise();
        break;

    default:
        break;
    }
    return 0;
}

static void ble_advertise(void)
{
    struct ble_hs_adv_fields fields;
    memset(&fields, 0, sizeof(fields));

    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.tx_pwr_lvl_is_present = 1;
    fields.tx_pwr_lvl = BLE_HS_ADV_TX_PWR_LVL_AUTO;
    fields.name = reinterpret_cast<const uint8_t *>(BLE_DEVICE_NAME);
    fields.name_len = strlen(BLE_DEVICE_NAME);
    fields.name_is_complete = 1;

    int rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gap_adv_set_fields: %d", rc);
        return;
    }

    struct ble_gap_adv_params adv_params;
    memset(&adv_params, 0, sizeof(adv_params));
    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;

    rc = ble_gap_adv_start(s_own_addr_type, nullptr, BLE_HS_FOREVER,
                           &adv_params, ble_gap_event, nullptr);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gap_adv_start: %d", rc);
        return;
    }
    ESP_LOGI(TAG, "рекламируемся как \"%s\"", BLE_DEVICE_NAME);
}

static void ble_scan(void)
{
    struct ble_gap_disc_params params;
    memset(&params, 0, sizeof(params));
    params.passive = 1;          // не шлём SCAN_REQ, просто слушаем
    params.filter_duplicates = 1;

    int rc = ble_gap_disc(s_own_addr_type, BLE_HS_FOREVER, &params, ble_gap_event, nullptr);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gap_disc: %d", rc);
        return;
    }
    ESP_LOGI(TAG, "сканирование запущено");
}

// Вызывается, когда контроллер и хост синхронизировались — до этого
// момента любые GAP-операции вернут ошибку.
static void ble_on_sync(void)
{
    ESP_ERROR_CHECK(ble_hs_util_ensure_addr(0) == 0 ? ESP_OK : ESP_FAIL);
    int rc = ble_hs_id_infer_auto(0, &s_own_addr_type);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_hs_id_infer_auto: %d", rc);
        return;
    }

    ble_advertise();
    ble_scan();
}

static void ble_on_reset(int reason)
{
    ESP_LOGW(TAG, "стек сброшен, причина %d", reason);
}

static void ble_host_task(void *param)
{
    nimble_port_run();              // блокируется до nimble_port_stop()
    nimble_port_freertos_deinit();
}

void ble_start(void)
{
    ESP_ERROR_CHECK(nimble_port_init());

    ble_hs_cfg.sync_cb = ble_on_sync;
    ble_hs_cfg.reset_cb = ble_on_reset;

    ble_svc_gap_init();
    ESP_ERROR_CHECK(ble_svc_gap_device_name_set(BLE_DEVICE_NAME) == 0 ? ESP_OK : ESP_FAIL);

    nimble_port_freertos_init(ble_host_task);
}
