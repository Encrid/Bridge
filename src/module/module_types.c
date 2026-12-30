/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "module.h"

static void unlist_type(bridge_world_t *w, const declared_type_t *c)
{
    uint32_t k = 0;

    while (w->types[k] != c)
        k++;
    w->type_count--;
    w->types[k] = w->types[w->type_count];
    abi_list_types(w);
}

static void drop_rows(bridge_world_t *w, const declared_type_t *c,
    enum bridge_on_unload policy)
{
    if (!policy)
        return;
    storage_drop(w->storage, c->type, policy);
    storage_mend_refs(w->storage);
    storage_free_empty(w->storage);
}

void module_delete_type(bridge_world_t *w, declared_type_t *c, bool drops)
{
    declared_type_t *named;
    uint32_t k = 0;
    bool kept = BRIDGE_CUT(delete_unused);

    drops &= !BRIDGE_CUT(strip_deleted);
    drop_rows(w, c, drops ? BRIDGE_STRIP : 0);
    storage_undeclare(w->storage, c->type);
    if (c->replaces)
        c->replaces->superseded = false;
    unlist_type(w, c);
    while (k < c->dep_count) {
        named = c->deps[k];
        named->users--;
        if ((!named->users && !named->declarers) & !kept)
            module_delete_type(w, named, drops);
        k++;
    }
    module_free_type(c);
}

static void release_type(bridge_world_t *w, declared_type_t *c,
    enum bridge_on_unload policy, bool found)
{
    bool kept = BRIDGE_CUT(delete_unused);

    if (found)
        c->users--;
    else
        c->declarers--;
    if (c->declarers)
        return;
    if (BRIDGE_CUT(lone_dropped) && found && c->users)
        drop_rows(w, c, BRIDGE_STRIP);
    drop_rows(w, c, found ? 0 : policy);
    if (!c->users & !kept)
        module_delete_type(w, c, policy != 0);
    w->layout_moved = 1;
}

void module_release_types(bridge_world_t *w, module_t *m, bool by_policy)
{
    enum bridge_on_unload policy = 0;
    uint32_t i = 0;

    m->declared_count += m->asked_count;
    m->asked_count = 0;
    while (i < m->declared_count) {
        if (m->policy[i] && m->declared[i]->declarers == 1)
            storage_let_keep(w->storage, m->declared[i]->type, false,
                true);
        i++;
    }
    while (i) {
        i--;
        if (by_policy)
            policy = m->policy[i] ? m->policy[i] : BRIDGE_STRIP;
        release_type(w, m->declared[i], policy, !m->policy[i]);
    }
    m->declared_count = 0;
}
