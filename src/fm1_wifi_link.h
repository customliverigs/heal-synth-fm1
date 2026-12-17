// SPDX-License-Identifier: GPL-3.0-only
// Include once in the fm1-base unity app, after gfx.c. See example/app.c.
#pragma once
#include "fm1_link_base.h"
#if !FM1B_WIFI_OWN
#error "The panel uses fm1-base's own Wi-Fi stack"
#endif
#ifndef FML_HOST_PLAYING
#define FML_HOST_PLAYING() 0
#endif
#ifndef FML_HOST_STOP
#define FML_HOST_STOP() ((void)0)
#endif
#ifndef FML_HOST_SELECT
#define FML_HOST_SELECT(on) ((void)(on))
#endif
#ifndef FML_HOST_IDLE
#define FML_HOST_IDLE() 1
#endif
#ifndef FML_INVALIDATE
#define FML_INVALIDATE() ((void)0)
#endif
#ifndef FML_FOLLOW_TRANSPORT
#define FML_FOLLOW_TRANSPORT 1
#endif
static struct {
    fml_bus bus;
    fml_clock clock;
    volatile uint8_t enabled, armed;
    uint8_t remote_play;
} fml_session;

static inline int fml_enabled(void) { return fml_session.enabled; }
static inline int fml_armed(void) { return fml_session.armed; }
static inline fml_frame fml_status(void) { return fml_read(&fml_session.bus); }
// One main-loop writer, preempted by one audio callback. Disable first.
static inline void fml_disarm(void) {
    fml_session.armed=0;
    __asm__ volatile("" ::: "memory");
    fml_session.clock=(fml_clock){0};
}
static inline void fml_arm(int on) {
    if (!on) fml_disarm();
    else if (fml_enabled()) fml_session.armed=1;
}
static inline void fml_stop_host(void) {
    fml_disarm();
    FML_HOST_STOP();
}
static inline void fml_select(int on) {
    if (!!on == fml_enabled()) return;
    fml_stop_host();
    FML_HOST_SELECT(!!on);
    fml_session.remote_play=0;
    fml_publish(&fml_session.bus,(fml_frame){0});
    fml_session.enabled=!!on;
    fml_enable(!!on);
}
#define FML_ENABLED() fml_enabled()
#define FML_BUSY() (fml_armed() || FML_HOST_PLAYING())
#define FML_CAN_SAVE() (!FML_BUSY() && FML_HOST_IDLE())
#define FML_PEER() fml_status().valid
#define FML_STOP() fml_stop_host()
#define FML_SELECT(on) fml_select(on)
#include "fml_store.h"
#include "fml_panel.h"

static inline int fml_active(void) { return fml_panel.page != FML_PAGE_CLOSED; }
static inline void fml_init(void) {
    memset(&fml_session,0,sizeof fml_session);
    memset(&fml_panel,0,sizeof fml_panel);
    fml_store_load();
}
static inline void fml_restore(void) {
    if (plat_wifi_get_mode()==WIFI_MODE_AUTO) fml_select(1);
}
static inline void fml_update(void) {
    if (!fml_enabled()) return;
    fml_frame previous_frame=fml_status();
    fml_frame f=fml_poll(&fml_session.bus);
    if (previous_frame.valid && !plat_link_peers()) {
        plat_link_enable(0);
        plat_link_set_tempo((int32_t)previous_frame.period);
        plat_link_enable(1);
    }
    if (FML_FOLLOW_TRANSPORT && f.valid && f.play!=fml_session.remote_play) {
        fml_session.remote_play=f.play;
        if (f.play) fml_arm(1);
        else fml_stop_host();
    }
}
// Return true to consume the entire input frame, including the closing gesture.
static inline int fml_input(uint32_t down,uint32_t keys,int open) {
    if (fml_active()) fml_panel_input(down,keys);
    else if (open && !keys) fml_panel_page(FML_PAGE_STATUS);
    else return 0;
    return 1;
}
static inline int fml_frame_ui(void) {
    fml_store_save_idle();
    if (!fml_active()) return 0;
    fml_panel_tick();
    fml_panel_draw();
    fml_panel_lights();
    return 1;
}
static inline fml_events fml_audio_block(uint32_t n,uint32_t rate,int advance_us) {
    if (!fml_armed() || !rate || !n) return (fml_events){0};
    return fml_render(&fml_session.clock,fml_status(),(uint32_t)plat_link_now(),n,rate,advance_us);
}
