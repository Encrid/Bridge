/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_ticks.h"

#ifdef BRIDGE_TEST_BUILD

    #include <stdatomic.h>

static _Atomic uint32_t *get_step(bool publishes)
{
    static _Atomic uint32_t steps[2] = { 1, 1 };

    return (&steps[publishes]);
}

uint32_t bridge_ticks_step(void)
{
    return (atomic_load_explicit(get_step(false), memory_order_relaxed));
}

void bridge_ticks_set(uint32_t step)
{
    atomic_store_explicit(get_step(false), step, memory_order_relaxed);
}

uint32_t bridge_publishes_step(void)
{
    return (atomic_load_explicit(get_step(true), memory_order_relaxed));
}

void bridge_publishes_set(uint32_t step)
{
    atomic_store_explicit(get_step(true), step, memory_order_relaxed);
}

#else

static_assert(true, "a build that is not a test build adds 1 to its counts");

#endif
