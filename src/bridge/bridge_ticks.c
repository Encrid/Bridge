/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_ticks.h"

#ifdef BRIDGE_TEST_BUILD

    #include <stdatomic.h>

static _Atomic uint32_t *get_step(void)
{
    static _Atomic uint32_t step = 1;

    return (&step);
}

uint32_t bridge_ticks_step(void)
{
    return (atomic_load_explicit(get_step(), memory_order_relaxed));
}

void bridge_ticks_set(uint32_t step)
{
    atomic_store_explicit(get_step(), step, memory_order_relaxed);
}

#else

static_assert(true, "a build that is not a test build adds 1 to its ticks");

#endif
