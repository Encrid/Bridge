/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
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

static void refill_short(bridge_world_t *w, module_t *m, uint32_t count)
{
    if (m->id_count - m->id_next >= count)
        return;
    storage_hand_out(w->storage, m->ids, m->id_next);
    block_refill(w, m);
    m->ids_log.tick = w->ticks;
}

static int spawn_now(bridge_world_t *w, const char *identity, uint64_t *ids,
    uint32_t count)
{
    module_t *m = bridge_find_writer(w, identity);

    if (!m)
        return (1);
    if (count && !ids) {
        say_error(w, "module '%s' spawns nothing: it gives no list", identity);
        return (1);
    }
    refill_short(w, m, count);
    if (m->id_count - m->id_next < count) {
        say_error(w, "module '%s' spawns nothing: it holds %u ids, and %u are "
            "asked", identity, m->id_count - m->id_next, count);
        return (1);
    }
    for (uint32_t i = 0; i < count; i++)
        (void)abi_spawn(m, nullptr, &ids[i]);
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
