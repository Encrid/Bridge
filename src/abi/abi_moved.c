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

const declared_type_t *abi_get_relaid(const declared_type_t *c)
{
    bool cut = BRIDGE_CUT(moved_names_moved);
    uint32_t k = 0;

    while (k < c->dep_count && (!c->deps[k]->superseded
        || (!c->deps[k]->runs && !cut)))
        k++;
    return (k < c->dep_count ? c->deps[k] : nullptr);
}

static bool has_field_at(const declared_type_t *c, uint32_t level)
{
    uint32_t k = 0;

    while (k < c->dep_count && c->deps[k]->level != level)
        k++;
    return (k < c->dep_count);
}

static const module_t *find_declarer(const module_t *m,
    const declared_type_t *type)
{
    const module_t *o = m->w->modules;
    const module_t *rival = abi_declares(m, type)
        && !BRIDGE_CUT(declare_rival) ? m : nullptr;

    while (o && !rival) {
        rival = abi_find_rival(o, m, type);
        o = o->next;
    }
    return (rival);
}

static const declared_type_t *find_at(const module_t *m, uint32_t level,
    const module_t **by, bool *more)
{
    const bridge_world_t *w = m->w;

    for (uint32_t i = 0; i < w->type_count; i++) {
        if (w->types[i]->level || !has_field_at(w->types[i], level))
            continue;
        w->types[i]->level = level + 1;
        *more = true;
        *by = find_declarer(m, w->types[i]);
        if (*by)
            return (w->types[i]);
    }
    return (nullptr);
}

const declared_type_t *abi_find_holder(const module_t *m,
    const declared_type_t *c, const module_t **by)
{
    const declared_type_t *holder = nullptr;
    bool more = true;

    for (uint32_t i = 0; i < m->w->type_count; i++)
        m->w->types[i]->level = m->w->types[i] == c;
    for (uint32_t level = 1; more && !holder; level++) {
        more = false;
        holder = find_at(m, level, by, &more);
        more &= !BRIDGE_CUT(holder_near);
    }
    return (holder);
}
