// SPDX-License-Identifier: GPL-3.0-only
// One main-loop producer, one preempting audio interrupt on the same core.
// No allocation, network operations, locks or 64-bit division in render.
#ifndef FM1_LINK_H
#define FM1_LINK_H
#include <stdint.h>

typedef struct {
    uint32_t us, period, phase;  // monotonic time, us/beat, microbeats into a 4/4 bar
    uint8_t valid, play;
} fml_frame;

typedef struct {
    fml_frame slot[2];
    volatile uint8_t current;
} fml_bus;

static inline void fml_publish(fml_bus *b, fml_frame f) {
    unsigned i = b->current ^ 1u;
    b->slot[i] = f;
    __asm__ volatile("" ::: "memory");
    b->current = (uint8_t)i;
}

static inline fml_frame fml_read(const fml_bus *b) {
    unsigned i = b->current;
    __asm__ volatile("" ::: "memory");
    return b->slot[i];
}

typedef struct {
    float phase;                // bounded to one bar, no long-session float drift
    uint32_t bars, last_us, period, last_tick;
    uint8_t running, locked, near_bar;
} fml_clock;

typedef struct {
    uint32_t start, tick;
    float age;                  // samples after tick at block start
    uint8_t fire, pulse;
} fml_events;

// Advance once per block. Positive advance compensates for output latency.
// Caller clears the clock on stop. While armed, wait for a real peer.
// Once launched, coast through peer loss and slew back via the shortest arc.
static inline fml_events fml_render(fml_clock *c, fml_frame f, uint32_t now,
                                   uint32_t frames, uint32_t rate, int advance_us) {
    fml_events out = {0};
    uint32_t age = now - f.us;
    c->locked = f.valid && age < 250000u && f.period >= 200000u &&
                f.period <= 1500000u && f.phase < 4000000u;
    if (c->locked) c->period = f.period;
    if (!c->locked && !c->running) { c->near_bar = 0; return out; }
    if (advance_us > 100000) advance_us = 100000;
    if (advance_us < -100000) advance_us = -100000;
    float target = f.phase * 0.000001f + ((int32_t)age + (float)advance_us) / c->period;
    if (target >= 4) target -= 4;
    if (target < 0) target += 4;
    float samples = rate * (c->period * 0.000001f);
    if (!c->running) {
        float until = (target == 0 ? 0 : 4 - target) * samples;
        // Interrupt jitter can move the boundary between adjacent calls.
        // Catch it in the new block instead of waiting another full bar.
        if (c->near_bar && target * samples < frames && now - c->last_us < 50000u)
            until = 0;
        c->near_bar = until < 2.5f * frames;
        c->last_us = now;
        if (until >= frames) return out;
        out.fire = 1;
        out.start = (uint32_t)until;
        c->running = 1;
        c->last_us = now + (uint32_t)(out.start * (1000000.0f / rate));
        c->phase = 0;
        c->bars = c->last_tick = 0;
        return out;
    }
    uint32_t dt = now - c->last_us;
    c->last_us = now;
    // A suspended callback must not cause a burst of catch-up notes.
    if (dt > 250000u) dt = (uint32_t)(frames * (1000000.0f / rate));
    float step = (float)dt / c->period;
    c->phase += step;
    if (c->locked) {
        float err = target - c->phase;
        if (err > 2) err -= 4;
        if (err < -2) err += 4;
        float limit = step * 0.02f;
        c->phase += err > limit ? limit : err < -limit ? -limit : err;
    }
    if (c->phase >= 4) { c->phase -= 4; c->bars++; }
    uint32_t in_bar = (uint32_t)(c->phase * 24);
    out.tick = c->bars * 96u + in_bar;
    out.age = (c->phase - in_bar * (1.0f / 24)) * samples;
    if (out.age < 0) out.age = 0;
    out.pulse = out.tick != c->last_tick;
    c->last_tick = out.tick;
    return out;
}
#endif
