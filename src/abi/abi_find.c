/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "abi_declare.h"
#include "abi_describe.h"

static uint32_t find_slot(const module_t *m, const declared_type_t *c)
{
    uint32_t end = m->declared_count + m->asked_count;
    uint32_t i = 0;

    while (i < end && m->declared[i] != c)
        i++;
    return (i);
}

static void ask_found(module_t *m, declared_type_t *c)
{
    uint32_t i = m->declared_count + m->asked_count;

    m->policy[i] = 0;
    m->declared[i] = c;
    m->may_write[i] = abi_may_hold(m, c, true);
    c->users++;
    m->asked_count++;
    if (m->in_init)
        abi_hold_asked(m);
}

void abi_hold_asked(module_t *m)
{
    uint32_t i = m->declared_count;

    if (!m->asked_count)
        return;
    m->declared_count += m->asked_count;
    m->found_count += m->in_init ? 0 : m->asked_count;
    m->asked_count = 0;
    while (i < m->declared_count) {
        storage_let_use(m->w->storage, m, m->declared[i]->type,
            m->may_write[i]);
        i++;
    }
    m->w->layout_moved = 1;
}

int abi_find(void *ud, const uint64_t *at, uint64_t *r)
{
    describing_t d = { .m = ud };
    declared_type_t *c;
    uint32_t i;

    r[0] = BRIDGE_NO_SLOT;
    if (abi_read_lookup(&d, at[0], "find"))
        return (1);
    c = (declared_type_t *)abi_find_described(&d);
    if (!c || !abi_may_hold(d.m, c, false))
        return (0);
    i = find_slot(d.m, c);
    if (i == d.m->declared_count + d.m->asked_count) {
        if (abi_make_slots(d.m))
            return (1);
        ask_found(d.m, c);
    }
    if (i < d.m->declared_count)
        r[0] = i;
    return (0);
}

bool abi_grow_slots(module_t *m, size_t n)
{
    void *declared;
    void *policy;
    void *writes;

    if (n <= m->slot_room)
        return (true);
    declared = realloc(m->declared, n * sizeof(*m->declared));
    policy = realloc(m->policy, n * sizeof(*m->policy));
    writes = realloc(m->may_write, n * sizeof(*m->may_write));
    if (declared)
        m->declared = declared;
    if (policy)
        m->policy = policy;
    if (writes)
        m->may_write = writes;
    if (!declared || !policy || !writes)
        return (false);
    m->slot_room = (uint32_t)n;
    return (true);
}
