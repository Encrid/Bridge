/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "abi.h"
#include "bridge_cut.h"

int abi_refuse(module_t *m, const char *format, ...)
{
    va_list args;

    if (m->refused)
        return (1);
    va_start(args, format);
    vsnprintf(m->why, sizeof(m->why), format, args);
    va_end(args);
    m->refused = 1;
    return (1);
}

int abi_alloc(void *ud, const uint64_t *a, uint64_t *r)
{
    module_t *m = ud;
    module_t *from = m->lender ? m->lender : m;
    uint64_t len = (a[0] + 7u) & ~7ull;
    bool none = BRIDGE_CUT(abi_alloc_none);
    bool over = BRIDGE_CUT(abi_alloc_exhausted);
    bool still = BRIDGE_CUT(abi_alloc_advance);
    bool dirty = BRIDGE_CUT(alloc_zero);

    if ((from->persistent <= 0) & !none)
        return (abi_refuse(m, "alloc: it stated that it keeps nothing in "
            "the persistent arena"));
    abi_take_range(from, len);
    if ((len > from->arena_left) & !over)
        return (abi_refuse(m, "alloc: its persistent of %lld bytes is "
            "exhausted", (long long)from->persistent));
    r[0] = from->arena_at;
    memset(m->w->shared + r[0], 0, len * !dirty);
    from->arena_at += (uint32_t)len * !still;
    from->arena_left -= (uint32_t)len;
    return (0);
}

bool abi_marks(module_t *m, uint32_t more)
{
    uint32_t want = m->mark_count + m->system_count + m->observer_count + 1;
    void *marks;

    want += more;
    if (want <= m->mark_room)
        return (true);
    marks = realloc(m->marks, want * sizeof(*m->marks));
    if (!marks)
        return (false);
    m->marks = marks;
    m->mark_room = want;
    return (true);
}

void abi_park(bridge_world_t *w, bridge_system_t *s)
{
    s->led = s->matched && storage_holds_rows(s->matched);
    if (s->matched)
        storage_forget(w->storage, s->matched);
    s->matched = nullptr;
    s->parked = 1;
    w->parked++;
}

void abi_unpark(bridge_world_t *w, bridge_system_t *s)
{
    storage_listener_t listener = { s->events, abi_hear, s };

    if (!s->parked)
        return;
    if (s->events)
        s->matched = storage_add_observer(w->storage, s->asked, s->terms,
            &listener);
    else if (s->terms)
        s->matched = storage_add_system(w->storage, s->asked, s->terms);
    if (s->matched)
        storage_keep_lead(s->matched, s->led);
    s->parked = 0;
    s->dirty = true;
    w->parked--;
}
