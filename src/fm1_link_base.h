// SPDX-License-Identifier: GPL-3.0-only
// Include after fm1-base's plat.h. All calls here belong to the main loop.
#ifndef FM1_LINK_BASE_H
#define FM1_LINK_BASE_H
#include "fm1_link.h"
#if !FM1B_LINK
#error "Enable link and the own Wi-Fi stack in fm1.toml"
#endif
static inline void fml_enable(int on) {
    if (on) plat_wifi_on(1);
    plat_link_enable(on);
    if (!on) plat_wifi_on(0);
}
// Only call from a deliberate local edit. Never echo polled tempo to peers.
// Use tenths of a BPM at the UI and rounded microseconds per beat on Link.
static inline int fml_request_tempo_x10(uint32_t bpm10) {
    if (bpm10 < 400u || bpm10 > 3000u || !plat_link_on() || !plat_link_peers())
        return 0;
    int32_t period = (int32_t)((600000000u + bpm10 / 2u) / bpm10);
    if (period != plat_link_mpb()) plat_link_set_tempo(period);
    return 1;
}
static inline fml_frame fml_poll(fml_bus *bus) {
    fml_frame f = {0};
    if (plat_link_on() && plat_link_peers()) {
        int64_t t = plat_link_now();
        int64_t beat = plat_link_beat_at(t);
        int32_t period = plat_link_mpb();
        if (beat != -1 && period >= 200000 && period <= 1500000) {
            f.us = (uint32_t)t;
            f.period = (uint32_t)period;
            f.phase = (uint32_t)plat_link_phase(beat, 4000000);
            f.play = !!plat_link_playing();
            f.valid = 1;
        }
    }
    fml_publish(bus, f);
    return f;
}
#endif
