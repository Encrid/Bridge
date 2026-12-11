/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_declare.h"
#include "abi_entry.h"

static int check_room(module_t *m, uint32_t at, uint32_t count,
    const char *what)
{
    if (at % 8)
        return (abi_refuse(m, "clone: its %s are not at a multiple of 8",
            what));
    if (!get_scratch(m, at, 8ull * count))
        return (abi_refuse(m, "clone: its %s lie outside the scratch arena",
            what));
    return (0);
}

static bool is_copied(const declared_type_t *c)
{
    return (!c->superseded && c->on_destroy != BRIDGE_ON_DESTROY_KEEP
        && c->storage != BRIDGE_SINGLETON);
}

static int check_grants(module_t *m, uint64_t id)
{
    const bridge_world_t *w = m->w;
    const declared_type_t *c;

    for (uint32_t i = 0; i < w->type_count; i++) {
        c = w->types[i];
        if (!is_copied(c) || !storage_has_type(w->storage, id, c->type))
            continue;
        if (!abi_is_writable(m, c))
            return (abi_refuse(m, "clone: it copies '%s', which it may not "
                "write: no grant says so", c->name));
    }
    return (0);
}

static int check_sources(module_t *m, const bridge_clone_t *c)
{
    const uint64_t *ids = get_scratch(m, c->from, 8ull * c->count);
    uint64_t id;

    for (uint32_t i = 0; i < c->count; i++) {
        memcpy(&id, &ids[i], 8);
        if (!id)
            return (abi_refuse(m, "clone: source %u is the id 0, which is "
                "no entity", i));
        if (check_grants(m, id))
            return (1);
    }
    return (0);
}

int abi_check_clone(module_t *m, const bridge_clone_t *c)
{
    const module_t *from = m->lender ? m->lender : m;

    if (!c->count)
        return (abi_refuse(m, "clone: its count is 0, and it clones one "
            "entity at least"));
    if (check_room(m, c->from, c->count, "sources")
        || check_room(m, c->out, c->count, "new ids")
        || check_sources(m, c))
        return (1);
    if (from->id_count - from->id_next >= c->count)
        return (0);
    if (from->spawns <= 0)
        return (abi_refuse(m, "clone: it stated that it spawns nothing"));
    if (from->ids_short)
        return (abi_refuse(m, "clone: [budget] entities of %u is reached",
            m->w->entities));
    return (abi_refuse(m, "clone: its spawns of %lld between two barriers "
        "are short of %u new ids", (long long)from->spawns, c->count));
}
