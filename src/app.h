// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "plat.h"
#define APP_NAME "HEAL"
#define APP_TAGLINE "HARMONIC INSTRUMENT"
#define APP_BLOCK 128u
#define APP_SPLASH_RGB RGB(142,166,124)
#define APP_CANVAS_PX (240u*60u)
#define APP_LOOP
#define APP_HOST_EXPECT
#define APP_WIFI_STORE
// Match the existing FM-1 panel, BLE and Link records. Leave CHOPPAH
// settings, patterns and pack metadata alone. Check for other data before saving.
enum { OBJ_PATCH, OBJ_PANEL, OBJ_BLE, OBJ_RESERVED_PAT, OBJ_NETWORKS, OBJ_NOBJ };
#define HS_SLOT 0xD4000u
#define HS_NET 0xD6000u
#define APP_STORE_MAP {HS_SLOT,0xDC000u,0xDE000u,0xDA000u,HS_NET}
uint8_t *app_wifi_store(void);
void app_wifi_store_dirty(void);
void app_init(void);
void app_ui_init(void);
void app_loop(void);
void app_frame(void);
void app_input_only(void);
void app_panic(void);
void app_render(int32_t *, uint32_t, uint32_t);
void app_say(const char *, const char *);
int app_expect(const char *, int *);
