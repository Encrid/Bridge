/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "abi_declare.h"

constexpr uint32_t CASCADES = 1u << SCHEMA_REF_CASCADE;
constexpr uint32_t INDEXED = CASCADES | 1u << SCHEMA_REF_CLEAR;
constexpr uint32_t KEEPS = 1u << SCHEMA_REF_KEEP;

static void list_ref(const schema_field_t *f, uint32_t at, void *ctx)
{
    uint32_t **out = ctx;

    **out = at << 1 | (f->kind == SCHEMA_REF_CASCADE);
    *out += 1;
}

static int list_refs(declaring_t *g)
{
    storage_refs_t *refs = &g->refs;
    uint32_t *out;

    refs->at = malloc((refs->count + refs->keeps) * sizeof(*refs->at));
    if (!refs->at)
        return (abi_refuse(g->m, "out of memory: there was none for the "
            "references of type '%s'", g->name));
    out = refs->at;
    (void)abi_walk_fields(&g->s, 0, &(field_walk_t){ INDEXED, list_ref,
        &out });
    (void)abi_walk_fields(&g->s, 0, &(field_walk_t){ KEEPS, list_ref, &out });
    return (0);
}

int abi_check_refs(declaring_t *g)
{
    const bridge_world_t *w = g->m->w;

    g->refs.at = nullptr;
    g->refs.count = abi_count_in(&g->s, INDEXED);
    g->refs.keeps = abi_count_in(&g->s, KEEPS);
    if (!g->refs.count && !g->refs.keeps)
        return (0);
    if (g->refs.count && !w->references)
        return (abi_refuse(g->m, "type '%s' holds a reference that clears "
            "or cascades, and [budget] references is none", g->name));
    if (g->d.storage == BRIDGE_SINGLETON && abi_count_in(&g->s, CASCADES)
        && !BRIDGE_CUT(single_cascade))
        return (abi_refuse(g->m, "type '%s' is a singleton, which is never "
            "destroyed, so it holds no reference that cascades", g->name));
    return (list_refs(g));
}
