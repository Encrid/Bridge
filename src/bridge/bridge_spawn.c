/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_inside.h"
#include "module.h"
#include "say.h"

module_t *bridge_find_writer(bridge_world_t *w, const char *identity)
{
    module_t *m;

    if (bridge_check_call(w, nullptr))
        return (nullptr);
    m = identity ? module_find(w, identity) : nullptr;
    if (!m || m->stopped) {
        say_error(w, "no running module '%s' writes", identity ? identity
            : "");
        return (nullptr);
    }
    m->refused = 0;
    return (m);
}

static int spawn_now(bridge_world_t *w, const char *identity, uint64_t *ids,
    uint32_t count)
{
    module_t *m = bridge_find_writer(w, identity);
    const module_t *from = m && m->lender ? m->lender : m;
    uint32_t i = 0;

    if (!m)
        return (1);
    if (count && !ids) {
        say_error(w, "module '%s' spawns nothing: it gives no list", identity);
        return (1);
    }
    if (from->id_count - from->id_next < count) {
        say_error(w, "module '%s' spawns nothing: it holds %u ids, and %u are "
            "asked", identity, from->id_count - from->id_next, count);
        return (1);
    }
    while (i < count && !abi_spawn(m, nullptr, &ids[i]))
        i++;
    return (0);
}

int bridge_spawn(bridge_world_t *w, const char *identity, uint64_t *ids,
    uint32_t count)
{
    bool owner;
    int result = 1;

    if (!bridge_enter(w, &owner))
        return (1);
    if (owner)
        result = spawn_now(w, identity, ids, count);
    bridge_leave(w, owner);
    return (result);
}

static int64_t alloc_now(bridge_world_t *w, const char *identity,
    const void *bytes, uint32_t len)
{
    module_t *m = bridge_find_writer(w, identity);
    uint64_t a[1] = { len };
    uint64_t r[1] = {};

    if (!m)
        return (-1);
    if (len && !bytes) {
        say_error(w, "module '%s' allocates nothing: it gives no bytes",
            identity);
        return (-1);
    }
    if (abi_alloc(m, a, r)) {
        say_error(w, "module '%s' allocates nothing: %s", identity, m->why);
        return (-1);
    }
    if (len)
        memcpy(w->shared + r[0], bytes, len);
    return ((int64_t)r[0]);
}

int64_t bridge_alloc(bridge_world_t *w, const char *identity,
    const void *bytes, uint32_t len)
{
    bool owner;
    int64_t result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner)
        result = alloc_now(w, identity, bytes, len);
    bridge_leave(w, owner);
    return (result);
}
