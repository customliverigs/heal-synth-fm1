// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#ifndef FML_STORE_OBJECT
#error "Reserve a dedicated store object and define FML_STORE_OBJECT"
#endif
#ifndef APP_WIFI_STORE
#error "Define APP_WIFI_STORE and declare both store hooks in app.h"
#endif
_Static_assert(PLAT_WIFI_STORE_SIZE == 336u, "Check the platform profile format before porting");
// Never replace a recognized older record. Keep keys out of project backups.
typedef struct {
    uint32_t tag;
    uint8_t profile[PLAT_WIFI_STORE_SIZE];
} fml_store_record;
static fml_store_record fml_store_net PLAT_POOL, fml_store_disk PLAT_POOL, fml_store_profile_buf PLAT_POOL;
static uint8_t fml_store_dirty, fml_store_error;
#define FML_RECORD_TAG 0x314c4657u
uint8_t *app_wifi_store(void) { return fml_store_net.profile; }
void app_wifi_store_dirty(void) { fml_store_dirty = 1; }

static void fml_store_load(void) {
    memset(&fml_store_net, 0, sizeof fml_store_net);
    fml_store_net.tag = FML_RECORD_TAG;
    fml_store_dirty = fml_store_error = 0;
    int n = plat_store_size(FML_STORE_OBJECT);
    if (n > 0) {
        if (n != sizeof fml_store_disk ||
            plat_store_load(FML_STORE_OBJECT, &fml_store_disk, sizeof fml_store_disk) != sizeof fml_store_disk ||
            fml_store_disk.tag != FML_RECORD_TAG || fml_store_disk.profile[0] != 0xa7 ||
            fml_store_disk.profile[1] != 2 || fml_store_disk.profile[2] > WIFI_MODE_AUTO) {
            fml_store_error = 2;
        } else fml_store_net = fml_store_disk;
    }
    fml_store_disk = fml_store_net;
}

static void fml_store_save_idle(void) {
    if (!fml_store_dirty || fml_store_error == 2 || !FML_CAN_SAVE()) return;
    fml_store_dirty = 0;
    // MAN is temporary while browsing. Reboot restores AUTO or OFF.
    fml_store_profile_buf = fml_store_net;
    fml_store_profile_buf.profile[2] = FML_ENABLED() ? WIFI_MODE_AUTO : WIFI_MODE_OFF;
    if (!fml_store_error && !memcmp(&fml_store_profile_buf, &fml_store_disk, sizeof fml_store_profile_buf)) return;
    if (plat_store_save(FML_STORE_OBJECT, &fml_store_profile_buf, sizeof fml_store_profile_buf) ||
        plat_store_load(FML_STORE_OBJECT, &fml_store_disk, sizeof fml_store_disk) != sizeof fml_store_disk ||
        memcmp(&fml_store_profile_buf, &fml_store_disk, sizeof fml_store_profile_buf)) {
        fml_store_error = 1;
        return;
    }
    fml_store_error = 0;
}
