/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_work.h"

#ifdef BRIDGE_TEST_BUILD

    #include <stdatomic.h>

static _Atomic uint64_t *get_steps(void)
{
    static _Atomic uint64_t steps;

    return (&steps);
}

void bridge_work(void)
{
    atomic_fetch_add_explicit(get_steps(), 1, memory_order_relaxed);
}

uint64_t bridge_work_done(void)
{
    return (atomic_load_explicit(get_steps(), memory_order_relaxed));
}

#else

static_assert(true, "a build that is not a test build counts no work");

#endif
