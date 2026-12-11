/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_declare.h"
#include "abi_describe.h"

static bool is_readable(const module_t *m, const declared_type_t *c)
{
    return (!abi_is_foreign(m, c->name)
        || abi_is_listed(m->read, m->read_count, c->name)
        || abi_is_listed(m->write, m->write_count, c->name));
}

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
    m->may_write[i] = abi_is_writable(m, c);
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
    if (!c || !is_readable(d.m, c))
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
