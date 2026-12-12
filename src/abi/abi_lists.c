/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "abi_declare.h"

constexpr uint32_t LISTS = 1u << SCHEMA_TEXT | 1u << SCHEMA_LIST;
constexpr uint32_t BARRED = LISTS | 1u << SCHEMA_REF_KEEP
    | 1u << SCHEMA_REF_CLEAR | 1u << SCHEMA_REF_CASCADE;

static void list_one(const schema_field_t *f, uint32_t at, list_lister_t *l)
{
    const declared_type_t *item = f->type;

    if (f->kind == SCHEMA_TEXT) {
        l->out[l->n++] = (storage_list_t){ at, 1, 0 };
        return;
    }
    l->out[l->n++] = (storage_list_t){ at, f->item_size, f->room };
    if (f->item == SCHEMA_STRUCT && abi_count_in(&item->s, BARRED))
        l->nested = true;
}

static void list_field(const schema_field_t *f, uint32_t base,
    list_lister_t *l)
{
    const declared_type_t *held = f->type;
    uint32_t inner = f->kind == SCHEMA_STRUCT ? held->s.field_count : 0;
    uint32_t at = base + f->offset;

    for (uint32_t i = 0; i < f->count * inner; i++)
        list_field(&held->s.fields[i % inner], at + i / inner * held->size,
            l);
    for (uint32_t j = 0; !inner && LISTS >> f->kind & 1 && j < f->count; j++)
        list_one(f, at + j * (uint32_t)sizeof(bridge_text_t), l);
}

static bool is_nested(declaring_t *g)
{
    list_lister_t l = { .out = g->lists.at };

    for (uint32_t k = 0; k < g->s.field_count; k++)
        list_field(&g->s.fields[k], 0, &l);
    return (l.nested);
}

int abi_check_lists(declaring_t *g)
{
    uint32_t count = abi_count_in(&g->s, LISTS);

    g->lists = (storage_lists_t){ nullptr, count };
    if (!count)
        return (0);
    if (!g->m->w->heap_len)
        return (abi_refuse(g->m, "type '%s' holds a list or a string, and "
            "[budget] heap is none", g->name));
    g->lists.at = malloc(count * sizeof(*g->lists.at));
    if (!g->lists.at)
        return (abi_refuse(g->m, "out of memory: there was none for the "
            "lists of type '%s'", g->name));
    if (!is_nested(g))
        return (0);
    free(g->lists.at);
    g->lists.at = nullptr;
    return (abi_refuse(g->m, "type '%s' holds a list whose items hold a "
        "string, a list or a reference", g->name));
}
