/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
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

static uint32_t get_reach(const bridge_world_t *w, const module_t *m,
    uint32_t count)
{
    uint32_t want = m->spawns > 0 ? (uint32_t)m->spawns : 0;
    uint32_t kept = m->id_count - m->id_next;

    if (kept >= count)
        return (kept);
    if (kept >= want)
        return (want);
    return (kept + storage_count_free(w->storage, m->range, want - kept));
}

static void refill_short(bridge_world_t *w, module_t *m, uint32_t count)
{
    bool enough = m->id_count - m->id_next >= count;

    if (count && !(enough & BRIDGE_CUT(spawn_work)))
        block_note_work(w, m);
    if (enough)
        return;
    storage_hand_out(w->storage, m->ids, m->id_next);
    block_refill(w, m);
    m->ids_log.tick = w->ticks;
}

static int spawn_now(bridge_world_t *w, const char *identity, uint64_t *ids,
    uint32_t count)
{
    module_t *m = bridge_find_writer(w, identity);
    uint32_t held;

    if (!m)
        return (1);
    if (count && !ids) {
        say_error(w, "module '%s' spawns nothing: it gives no list", identity);
        return (1);
    }
    held = get_reach(w, m, count);
    if (held < count) {
        refill_short(w, m, count * BRIDGE_CUT(spawn_short));
        say_error(w, "module '%s' spawns nothing: it holds %u ids, and %u are "
            "asked", identity, held, count);
        return (1);
    }
    refill_short(w, m, count);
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
