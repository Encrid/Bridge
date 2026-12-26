/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_declare.h"
#include "bridge_cut.h"

const char *const ABI_STORAGE_NAMES[ABI_STORAGE_COUNT] = {
    "",
    "a table",
    "a sparse set",
    "a toggle",
    "direct-indexed",
    "a singleton",
    "a message"
};

bool abi_names_relaid(const declared_type_t *c)
{
    bool cut = BRIDGE_CUT(moved_names_moved);
    uint32_t k = 0;

    while (k < c->dep_count && (!c->deps[k]->superseded
        || (!c->deps[k]->runs && !cut)))
        k++;
    return (k < c->dep_count);
}

static bool has_field_of(const declared_type_t *other,
    const declared_type_t *c)
{
    uint32_t k = 0;

    while (k < other->dep_count && other->deps[k] != c)
        k++;
    return (k < other->dep_count);
}

static const module_t *find_declarer(const module_t *m,
    const declared_type_t *type)
{
    const module_t *o = m->w->modules;
    const module_t *rival = abi_declares(m, type)
        && !BRIDGE_CUT(declare_twice) ? m : nullptr;

    while (o && !rival) {
        rival = abi_find_rival(o, m, type);
        o = o->next;
    }
    return (rival);
}

const declared_type_t *abi_find_holder(const module_t *m,
    const declared_type_t *c, const module_t **by)
{
    const bridge_world_t *w = m->w;
    uint32_t i = 0;

    while (i < w->type_count) {
        *by = has_field_of(w->types[i], c) ? find_declarer(m, w->types[i])
            : nullptr;
        if (*by)
            return (w->types[i]);
        i++;
    }
    return (nullptr);
}
