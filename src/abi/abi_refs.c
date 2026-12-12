/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "abi_declare.h"

constexpr uint32_t CLEARS = 1u << SCHEMA_REF_CLEAR;
constexpr uint32_t CASCADES = 1u << SCHEMA_REF_CASCADE;

uint32_t abi_count_in(const schema_t *s, uint32_t kinds)
{
    const schema_field_t *f;
    const declared_type_t *held;
    uint32_t count = 0;

    for (uint32_t k = 0; k < s->field_count; k++) {
        f = &s->fields[k];
        held = f->type;
        if (f->kind == SCHEMA_STRUCT)
            count += f->count * abi_count_in(&held->s, kinds);
        else if (kinds >> f->kind & 1)
            count += f->count;
    }
    return (count);
}

static void list_field(const schema_field_t *f, uint32_t base, lister_t *l)
{
    const declared_type_t *held = f->type;
    uint32_t inner = f->kind == SCHEMA_STRUCT ? held->s.field_count : 0;
    uint32_t at = base + f->offset;

    for (uint32_t i = 0; i < f->count * inner; i++)
        list_field(&held->s.fields[i % inner], at + i / inner * held->size,
            l);
    for (uint32_t j = 0; !inner && j < f->count; j++) {
        if (!l->keeps && f->kind == SCHEMA_REF_CLEAR)
            l->out[l->n++] = (at + j * 8) << 1;
        if (!l->keeps && f->kind == SCHEMA_REF_CASCADE)
            l->out[l->n++] = (at + j * 8) << 1 | 1;
        if (l->keeps && f->kind == SCHEMA_REF_KEEP)
            l->out[l->n++] = (at + j * 8) << 1;
    }
}

static int list_refs(declaring_t *g)
{
    storage_refs_t *refs = &g->refs;
    lister_t l = { nullptr, 0, false };

    refs->at = malloc((refs->count + refs->keeps) * sizeof(*refs->at));
    if (!refs->at)
        return (abi_refuse(g->m, "out of memory: there was none for the "
            "references of type '%s'", g->name));
    l.out = refs->at;
    for (uint32_t k = 0; k < 2 * g->s.field_count; k++) {
        l.keeps = k >= g->s.field_count;
        list_field(&g->s.fields[k % g->s.field_count], 0, &l);
    }
    return (0);
}

int abi_check_refs(declaring_t *g)
{
    const bridge_world_t *w = g->m->w;

    g->refs.at = nullptr;
    g->refs.count = abi_count_in(&g->s, CLEARS | CASCADES);
    g->refs.keeps = abi_count_in(&g->s, 1u << SCHEMA_REF_KEEP);
    if (!g->refs.count && !g->refs.keeps)
        return (0);
    if (g->refs.count && !w->references)
        return (abi_refuse(g->m, "type '%s' holds a reference that clears "
            "or cascades, and [budget] references is none", g->name));
    if (g->d.storage == BRIDGE_SINGLETON && abi_count_in(&g->s, CASCADES))
        return (abi_refuse(g->m, "type '%s' is a singleton, which is never "
            "destroyed, so it holds no reference that cascades", g->name));
    return (list_refs(g));
}
