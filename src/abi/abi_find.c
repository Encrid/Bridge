/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "abi_declare.h"
#include "abi_describe.h"
#include "bridge_cut.h"

static uint32_t find_slot(const module_t *m, const declared_type_t *c)
{
    uint32_t end = m->declared_count + m->asked_count;
    uint32_t i = 0;

    while (i < end && m->declared[i] != c)
        i++;
    return (i);
}

static int ask_found(module_t *m, declared_type_t *c)
{
    uint32_t i = m->declared_count + m->asked_count;

    if (BRIDGE_CUT(find_takes))
        free(malloc(1));
    if (abi_check_spans(m, 1, 0, 0))
        return (1);
    m->policy[i] = 0;
    m->declared[i] = c;
    m->may_write[i] = abi_may_hold(m, c, true);
    c->users++;
    m->asked_count++;
    if (m->in_init)
        abi_hold_asked(m);
    return (0);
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
    if (i == d.m->declared_count + d.m->asked_count && !d.m->ending
        && ask_found(d.m, c))
        return (1);
    if (i < d.m->declared_count)
        r[0] = i;
    return (0);
}

bool abi_make_slots(module_t *m)
{
    const size_t n = (size_t)m->w->max_types + 1u;

    m->declared = calloc(n, sizeof(*m->declared));
    m->policy = calloc(n, sizeof(*m->policy));
    m->may_write = calloc(n, sizeof(*m->may_write));
    return (m->declared && m->policy && m->may_write
        && storage_make_writable(m->w->storage, m));
}
