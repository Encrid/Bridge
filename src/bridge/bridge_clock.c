/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdatomic.h>

#include "bridge_inside.h"
#include "say.h"

int bridge_take_clock(bridge_world_t *w, const bridge_config_t *cfg)
{
    if (cfg->clock_ud && !cfg->clock) {
        say_error(w, "clock_ud is set, but clock is null");
        return (1);
    }
    w->clock = cfg->clock;
    w->clock_ud = cfg->clock_ud;
    return (0);
}

uint64_t bridge_now(bridge_world_t *w)
{
    uint64_t last;
    uint64_t now;

    if (!w->clock)
        return (os_get_now());
    now = w->clock(w->clock_ud);
    last = atomic_load_explicit(&w->clock_last, memory_order_relaxed);
    while (now >= last) {
        if (atomic_compare_exchange_weak_explicit(&w->clock_last, &last, now,
            memory_order_relaxed, memory_order_relaxed))
            return (now);
    }
    atomic_fetch_add_explicit(&w->clock_back, 1, memory_order_relaxed);
    return (last);
}

void bridge_say_clock(bridge_world_t *w)
{
    say_held_t about = { { nullptr, nullptr, BRIDGE_WARN }, &w->clock_gap,
        0, 0 };
    uint64_t back;

    if (!atomic_load_explicit(&w->clock_back, memory_order_relaxed))
        return;
    back = atomic_exchange_explicit(&w->clock_back, 0, memory_order_relaxed);
    about.amount = back;
    about.at = atomic_load_explicit(&w->clock_last, memory_order_relaxed);
    say_gapped(w, &about, "the clock of the host went back on %llu reads, "
        "so Bridge kept its last time", (unsigned long long)back);
}

void bridge_flush_clock(bridge_world_t *w)
{
    say_held_t about = { { nullptr, nullptr, BRIDGE_WARN }, &w->clock_gap,
        0, 0 };
    uint64_t back;

    back = atomic_exchange_explicit(&w->clock_back, 0, memory_order_relaxed);
    if (back) {
        w->clock_gap.held++;
        w->clock_gap.sum += back;
    }
    say_flushed(w, &about, "the clock of the host went back");
}
