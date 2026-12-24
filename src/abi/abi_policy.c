/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_declare.h"
#include "bridge_cut.h"

static int check_grant(declaring_t *g)
{
    module_t *m = g->m;
    bool deaf = BRIDGE_CUT(abi_read_grant);
    bool open = BRIDGE_CUT(abi_declare_ungranted);
    bool granted = (abi_is_listed(m->read, m->read_count, g->name) & !deaf)
        || abi_is_listed(m->write, m->write_count, g->name);

    if ((abi_is_foreign(m, g->name) && !granted) & !open)
        return (abi_refuse(m, "it may not declare '%s': that is another "
            "namespace's, and no grant names it", g->name));
    return (0);
}

int abi_check_policy(declaring_t *g)
{
    module_t *m = g->m;
    const bridge_declaration_t *d = &g->d;
    bool unload = BRIDGE_CUT(abi_on_unload_unset);
    bool layout = BRIDGE_CUT(abi_declare_storage);

    if (check_grant(g))
        return (1);
    if ((d->on_unload < BRIDGE_STRIP) & !unload)
        return (abi_refuse(m, "type '%s': on_unload is unset", g->name));
    if (d->on_unload > BRIDGE_DELETE)
        return (abi_refuse(m, "type '%s': on_unload is %u, which is no value "
            "of enum bridge_on_unload", g->name, (unsigned)d->on_unload));
    if ((d->storage < BRIDGE_TABLE) & !layout)
        return (abi_refuse(m, "type '%s': its storage layout is unset",
            g->name));
    if (d->storage > BRIDGE_MESSAGE)
        return (abi_refuse(m, "type '%s': its storage layout is %u, which is "
            "no value of enum bridge_storage", g->name, (unsigned)d->storage));
    return (0);
}

void abi_hold_declared(const declaring_t *g, uint32_t i)
{
    module_t *m = g->m;
    declared_type_t *c = g->c;

    m->policy[i] = g->d.on_unload;
    storage_let_keep(m->w->storage, c->type,
        c->on_destroy == BRIDGE_ON_DESTROY_KEEP,
        c->on_clone == BRIDGE_ON_CLONE_COPY);
    c->declarers++;
    m->w->layout_moved = 1;
}
