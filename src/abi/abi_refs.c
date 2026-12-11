/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "abi_declare.h"

static uint32_t count_in(const schema_t *s, bool cascade)
{
    const schema_field_t *f;
    const declared_type_t *held;
    uint32_t count = 0;

    for (uint32_t k = 0; k < s->field_count; k++) {
        f = &s->fields[k];
        held = f->type;
        if (f->kind == SCHEMA_STRUCT)
            count += f->count * count_in(&held->s, cascade);
        else if (f->kind == SCHEMA_REF_CASCADE
            || (!cascade && f->kind == SCHEMA_REF_CLEAR))
            count += f->count;
    }
    return (count);
}

static uint32_t list_field(const schema_field_t *f, uint32_t base,
    uint32_t *out, uint32_t n)
{
    const declared_type_t *held = f->type;
    uint32_t inner = f->kind == SCHEMA_STRUCT ? held->s.field_count : 0;
    uint32_t at = base + f->offset;

    for (uint32_t i = 0; i < f->count * inner; i++)
        n = list_field(&held->s.fields[i % inner],
            at + i / inner * held->size, out, n);
    for (uint32_t j = 0; !inner && j < f->count; j++) {
        if (f->kind == SCHEMA_REF_CLEAR)
            out[n++] = (at + j * 8) << 1;
        if (f->kind == SCHEMA_REF_CASCADE)
            out[n++] = (at + j * 8) << 1 | 1;
    }
    return (n);
}

int abi_check_refs(declaring_t *g)
{
    const bridge_world_t *w = g->m->w;

    g->refs = nullptr;
    g->ref_count = count_in(&g->s, false);
    if (!g->ref_count)
        return (0);
    if (!w->references)
        return (abi_refuse(g->m, "type '%s' holds a reference that clears "
            "or cascades, and [budget] references is none", g->name));
    if (g->d.storage == BRIDGE_SINGLETON && count_in(&g->s, true))
        return (abi_refuse(g->m, "type '%s' is a singleton, which is never "
            "destroyed, so it holds no reference that cascades", g->name));
    g->refs = malloc(g->ref_count * sizeof(*g->refs));
    if (!g->refs)
        return (abi_refuse(g->m, "out of memory: there was none for the "
            "references of type '%s'", g->name));
    for (uint32_t k = 0, n = 0; k < g->s.field_count; k++)
        n = list_field(&g->s.fields[k], 0, g->refs, n);
    return (0);
}
