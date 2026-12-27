/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "abi_declare.h"
#include "bridge_cut.h"

static declared_type_t *alloc_type(declaring_t *g)
{
    bridge_world_t *w = g->m->w;
    declared_type_t *c = calloc(1, sizeof(*c));
    void *types = abi_grow_types(w);
    uint32_t held = g->s.field_count;

    if (c) {
        c->name = copy_text(g->name, strlen(g->name));
        c->deps = calloc(held ? held : 1, sizeof(*c->deps));
    }
    if (c && c->name && c->deps && types)
        return (c);
    module_free_type(c);
    return (nullptr);
}

static declared_type_t *take_room(declaring_t *g, declared_type_t *c,
    const storage_shape_t *shape)
{
    c->type = storage_declare(g->m->w->storage, shape);
    if (c->type)
        c->zero = calloc(1, shape->size ? shape->size : 1);
    if (!c->type || c->zero)
        return (c);
    if (!BRIDGE_CUT(abi_unmade_stays))
        storage_undeclare(g->m->w->storage, c->type);
    module_free_type(c);
    return (nullptr);
}

static void hold_named(declared_type_t *c)
{
    declared_type_t *held;
    uint32_t k = 0;

    while (k < c->s.field_count) {
        held = c->s.fields[k].type;
        if (held) {
            c->deps[c->dep_count++] = held;
            held->users++;
        }
        k++;
    }
}

static void keep_type(declaring_t *g, declared_type_t *c)
{
    bridge_world_t *w = g->m->w;

    c->s = g->s;
    c->kind = g->d.kind;
    c->storage = g->d.storage;
    c->on_destroy = g->d.on_destroy;
    c->on_clone = g->d.on_clone;
    c->size = g->d.size;
    c->align = g->d.align;
    c->fingerprint = g->print;
    c->desc = g->text;
    c->desc_len = g->d.desc_len;
    g->text = nullptr;
    c->replaces = g->was;
    c->lists = g->lists.at;
    c->list_count = g->lists.count;
    storage_set_refs(w->storage, c->type, &g->refs);
    storage_set_lists(w->storage, c->type, &g->lists);
    w->types[w->type_count++] = c;
    hold_named(c);
}

int abi_make_type(declaring_t *g)
{
    storage_shape_t shape = { g->d.size, g->d.align, g->d.storage, 0,
        g->name };
    declared_type_t *c;

    if (abi_read_layout(g))
        return (1);
    c = alloc_type(g);
    shape.lists = g->lists.count;
    shape.declared = c;
    if (c)
        c = take_room(g, c, &shape);
    if (c && c->type) {
        if (g->was)
            g->was->superseded = true;
        keep_type(g, c);
        abi_list_types(g->m->w);
        g->c = c;
        return (0);
    }
    return (abi_say_unmade(g, c));
}
