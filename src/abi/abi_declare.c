/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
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

bool abi_may_hold(const module_t *m, const declared_type_t *c, bool write)
{
    return (!abi_is_foreign(m, c->name)
        || abi_is_listed(m->write, m->write_count, c->name)
        || (!write && abi_is_listed(m->read, m->read_count, c->name)));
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
        m->may_write[i] = abi_may_hold(m, c, true);
        storage_let_use(m->w->storage, m, c->type, m->may_write[i]);
        m->declared_count++;
        abi_hold_declared(g, i);
    } else if (!m->policy[i] & !BRIDGE_CUT(declare_found)) {
        c->users--;
        abi_hold_declared(g, i);
    }
    return (i);
}

static bool holds_name(const module_t *m, const char *name)
{
    uint32_t i = 0;

    while (i < m->declared_count && strcmp(m->declared[i]->name, name))
        i++;
    return (i < m->declared_count);
}

int abi_declare(void *ud, const uint64_t *at, uint64_t *r)
{
    declaring_t g = { .m = ud };

    if (read_stated(&g, at[0]) || abi_check_stated(&g))
        return (1);
    if (!holds_name(g.m, g.name) && abi_check_spans(g.m, 1, 0, 0))
        return (1);
    if (abi_replace_type(&g))
        return (1);
    if (!g.c && abi_make_type(&g))
        return (1);
    r[0] = take_slot(&g);
    return (0);
}
