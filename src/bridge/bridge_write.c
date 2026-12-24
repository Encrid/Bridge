/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_inside.h"
#include "say.h"

static uint64_t find_slot(const module_t *m, uint32_t type)
{
    const bridge_world_t *w = m->w;
    const declared_type_t *c = type < w->listed_count ? w->listed[type]
        : nullptr;
    uint32_t slot = 0;

    while (c && slot < m->declared_count && m->declared[slot] != c)
        slot++;
    return (c && slot < m->declared_count ? slot : UINT64_MAX);
}

static int queue_edit(module_t *m, const bridge_edit_t *e)
{
    uint64_t a[3] = { e ? e->id : 0, e ? find_slot(m, e->type) : 0 };
    uint64_t r[1] = {};

    if (!e)
        return (abi_refuse(m, "it gives no list"));
    if (e->kind == BRIDGE_EDIT_DESTROY)
        return (abi_destroy(m, a, r));
    if (a[1] == UINT64_MAX)
        return (abi_refuse(m, "it names type %u, which it did not declare",
            e->type));
    if (e->kind == BRIDGE_EDIT_DETACH)
        return (abi_detach(m, a, r));
    if (e->kind == BRIDGE_EDIT_SEND)
        return (bridge_send_edit(m, e, a[1]));
    if (e->kind != BRIDGE_EDIT_ATTACH)
        return (bridge_check_toggle(m, e, a[1]));
    if (e->value && bridge_stage_value(m, m->declared[a[1]], e->value))
        return (1);
    a[2] = e->value ? m->scratch : BRIDGE_ZEROED;
    return (abi_attach(m, a, r));
}

static int queue_all(module_t *m, const bridge_edit_t *edits, uint32_t count)
{
    uint32_t was[2] = { m->queue_len, m->mark_count };
    uint64_t turn = m->turn;
    uint32_t i = 0;

    m->refused = 0;
    m->skipped = 0;
    m->list_from = was[0];
    m->turn = TURN_LIFECYCLE | m->w->turns++;
    while (i < count && !queue_edit(m, edits ? &edits[i] : nullptr))
        i++;
    if (i == count) {
        block_note_work(m->w, m);
        return (0);
    }
    m->queue_len = was[0];
    m->mark_count = was[1];
    m->list_from = 0;
    m->turn = turn;
    block_write_room(m);
    return (1);
}

static int write_now(bridge_world_t *w, const char *identity,
    const bridge_edit_t *edits, uint32_t count)
{
    module_t *m = bridge_find_writer(w, identity);
    uint32_t of_list;
    int toggled;
    int skipped;

    if (!m)
        return (1);
    if (queue_all(m, edits, count)) {
        say_error(w, "module '%s' writes nothing: %s", identity, m->why);
        return (1);
    }
    w->writer = m;
    block_barrier_once(w);
    of_list = m->skipped;
    block_barrier_passes(w);
    w->writer = nullptr;
    m->skipped = of_list;
    toggled = bridge_apply_toggles(w, m, edits, count);
    skipped = bridge_say_skipped(w, m);
    return (toggled ? toggled : skipped);
}

int bridge_write(bridge_world_t *w, const char *identity,
    const bridge_edit_t *edits, uint32_t count)
{
    bool owner;
    int result = 1;
    uint32_t was[2];

    if (!bridge_enter(w, &owner))
        return (1);
    was[0] = w->turns;
    was[1] = w->barriers;
    if (owner)
        result = write_now(w, identity, edits, count);
    if (owner && result)
        bridge_give_turns(w, was[0], was[1]);
    bridge_leave(w, owner);
    return (result);
}
