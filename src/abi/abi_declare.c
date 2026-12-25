/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "abi_declare.h"
#include "abi_entry.h"
#include "bridge_cut.h"

static int read_stated(declaring_t *g, uint64_t at)
{
    module_t *m = g->m;
    bridge_declaration_t *d = &g->d;
    const void *stated = abi_get_stated(m, at, sizeof(*d), "declare");
    bool late = BRIDGE_CUT(abi_declare_in_init);
    const char *name;

    if (!stated)
        return (1);
    memcpy(d, stated, sizeof(*d));
    if ((!m->in_init) & !late)
        return (abi_refuse(m, "declare is called outside init"));
    name = get_scratch(m, d->name, d->name_len);
    g->desc = get_scratch(m, d->desc, d->desc_len);
    if (abi_check_name(m, "declare", name, d->name_len) || !name
        || (!g->desc && d->kind != BRIDGE_TAG))
        return (abi_refuse(m, "declare: a name or a descriptor lies outside "
            "the scratch arena"));
    memcpy(g->name, name, d->name_len);
    g->name[d->name_len] = 0;
    return (0);
}

int abi_make_slots(module_t *m)
{
    size_t n = m->declared_count + m->asked_count + 1;
    void *declared = realloc(m->declared, n * sizeof(*m->declared));
    void *policy = realloc(m->policy, n * sizeof(*m->policy));
    void *writes = realloc(m->may_write, n * sizeof(*m->may_write));

    if (declared)
        m->declared = declared;
    if (policy)
        m->policy = policy;
    if (writes)
        m->may_write = writes;
    if (declared && policy && writes && storage_make_writable(m->w->storage, m))
        return (0);
    return (abi_refuse(m, "out of memory: there was none for what it "
        "declares"));
}

bool abi_is_writable(const module_t *m, const declared_type_t *c)
{
    return (!abi_is_foreign(m, c->name)
        || abi_is_listed(m->write, m->write_count, c->name));
}

static uint32_t take_slot(const declaring_t *g)
{
    module_t *m = g->m;
    declared_type_t *c = g->c;
    uint32_t i = 0;

    while (i < m->declared_count && m->declared[i] != c
        && (!g->was || m->declared[i] != g->was))
        i++;
    if (i < m->declared_count && m->declared[i] != c)
        abi_take_found(g, i);
    if (i == m->declared_count) {
        m->declared[i] = c;
        m->may_write[i] = abi_is_writable(m, c);
        storage_let_use(m->w->storage, m, c->type, m->may_write[i]);
        m->declared_count++;
        abi_hold_declared(g, i);
    } else if (!m->policy[i] & !BRIDGE_CUT(declare_found)) {
        c->users--;
        abi_hold_declared(g, i);
    }
    return (i);
}

int abi_declare(void *ud, const uint64_t *at, uint64_t *r)
{
    declaring_t g = { .m = ud };

    if (read_stated(&g, at[0]) || abi_make_slots(g.m) || abi_check_stated(&g))
        return (1);
    if (abi_replace_type(&g))
        return (1);
    if (!g.c && abi_make_type(&g))
        return (1);
    r[0] = take_slot(&g);
    return (0);
}
