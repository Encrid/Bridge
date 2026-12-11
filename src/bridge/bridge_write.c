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
    uint64_t a[3] = { e->id, find_slot(m, e->type), BRIDGE_ZEROED };
    uint64_t r[1] = {};

    if (e->kind == BRIDGE_EDIT_DESTROY)
        return (abi_destroy(m, a, r));
    if (a[1] == UINT64_MAX)
        return (abi_refuse(m, "it names type %u, which it did not declare",
            e->type));
    if (e->kind == BRIDGE_EDIT_DETACH)
        return (abi_detach(m, a, r));
    if (e->kind != BRIDGE_EDIT_ATTACH)
        return (abi_refuse(m, "an edit of kind %u is no kind", e->kind));
    if (e->value && m->declared[a[1]]->size > m->scratch_len)
        return (abi_refuse(m, "the value of '%s' does not fit in its scratch "
            "arena", m->declared[a[1]]->name));
    if (e->value) {
        memcpy(m->priv + m->scratch, e->value, m->declared[a[1]]->size);
        a[2] = m->scratch;
    }
    return (abi_attach(m, a, r));
}

static int queue_all(module_t *m, const bridge_edit_t *edits, uint32_t count)
{
    uint32_t len = m->queue_len;
    uint32_t marks = m->mark_count;
    uint32_t i = 0;

    m->refused = 0;
    block_note_work(m->w, m);
    m->turn = TURN_LIFECYCLE | m->w->turns++;
    if (count && !edits)
        return (abi_refuse(m, "it gives no list"));
    if (!abi_marks(m, 0))
        return (abi_refuse(m, "out of memory: there was none for the mark of "
            "its queue"));
    while (i < count && !queue_edit(m, &edits[i]))
        i++;
    if (i == count)
        return (0);
    m->queue_len = len;
    m->mark_count = marks;
    block_write_room(m);
    return (1);
}

static int write_now(bridge_world_t *w, const char *identity,
    const bridge_edit_t *edits, uint32_t count)
{
    module_t *m = bridge_find_writer(w, identity);

    if (!m)
        return (1);
    if (queue_all(m, edits, count)) {
        say_error(w, "module '%s' writes nothing: %s", identity, m->why);
        return (1);
    }
    block_barrier(w);
    return (0);
}

int bridge_write(bridge_world_t *w, const char *identity,
    const bridge_edit_t *edits, uint32_t count)
{
    bool owner;
    int result = 1;

    if (!bridge_enter(w, &owner))
        return (1);
    if (owner)
        result = write_now(w, identity, edits, count);
    bridge_leave(w, owner);
    return (result);
}
