/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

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

void module_free_type(declared_type_t *c)
{
    if (!c)
        return;
    schema_free(&c->s);
    free(c->runs);
    free(c->deps);
    free(c->name);
    free(c->zero);
    free(c->desc);
    free(c);
}

static void delete_type(bridge_world_t *w, declared_type_t *c)
{
    declared_type_t *named;
    uint32_t k = 0;
    bool kept = BRIDGE_CUT(delete_unused);

    storage_undeclare(w->storage, c->type);
    c->lists = nullptr;
    unlist_type(w, c);
    while (k < c->dep_count) {
        named = c->deps[k];
        named->users--;
        if ((!named->users && !named->declarers) & !kept)
            delete_type(w, named);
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
    if (policy && !(found && c->users)) {
        storage_drop(w->storage, c->type, policy);
        storage_mend_refs(w->storage);
        storage_free_empty(w->storage);
    }
    if (!c->users & !kept)
        delete_type(w, c);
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
