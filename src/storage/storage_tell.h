/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_TELL_H
    #define BRIDGE_SRC_STORAGE_TELL_H

    #include "bridge_cut.h"
    #include "storage_move.h"
    #include "storage_value.h"

static inline bool is_alive(const storage_t *r, uint64_t id)
{
    uint32_t index = (uint32_t)id;

    if (!index || index >= r->high || r->index[index].table == DEAD)
        return (false);
    return (r->index[index].generation == (uint32_t)(id >> 32));
}

static inline void leave_apart(storage_t *r, uint32_t index)
{
    uint32_t slot = 0;

    while (slot < r->set_room) {
        if (r->set_type[slot] && get_where(r, slot)[index])
            leave_set(r, slot, index);
        slot++;
    }
    slot = 0;
    while (slot < r->direct_room) {
        if (r->direct_type[slot] && set_has(get_given(r, slot), index))
            give_cell(r, slot, index, false);
        slot++;
    }
}

[[gnu::always_inline]] static inline void kill_entity(storage_t *r,
    uint32_t index)
{
    bridge_entity_t *p = &r->index[index];
    uint32_t next = p->generation + 1;

    if (r->apart)
        leave_apart(r, index);
    if (p->table)
        remove_row(r, p->table, p->row);
    r->w->index[index] = (bridge_entity_t){ 0, 0, DEAD };
    p->table = DEAD;
    p->generation = next >= DEAD ? 1 : next;
    set_take(r->husks, index);
    stamp_page(r, index);
    if (r->ranged && bits_has(r->ranged, index)) {
        p->row = 0;
        storage_free_ranged(r, index);
        return;
    }
    p->row = r->free_head;
    r->free_head = index;
}

static inline uint32_t get_owed(const storage_t *r, const storage_terms_t *o,
    const seen_t *seen)
{
    const uint64_t *before = seen->before;
    const uint64_t *after = seen->after;
    bool was = !set_is_empty(r, before) && terms_match(o, before);
    bool is = after && !set_is_empty(r, after) && terms_match(o, after);
    bool no_enter = BRIDGE_CUT(told_enter);
    bool no_attach = BRIDGE_CUT(told_attach);
    uint32_t owed = was ? 0 : BRIDGE_ON_ENTER * !no_enter;
    uint32_t k = 0;

    if (!is)
        return (was ? BRIDGE_ON_LEAVE & o->events : 0);
    while ((seen->attached && k < o->count) & !no_attach) {
        if (o->oper[k] != BRIDGE_NOT && set_has(seen->attached, o->type[k]))
            owed |= BRIDGE_ON_ATTACH;
        k++;
    }
    return (owed & o->events);
}

static inline void tell_observers(const storage_t *r, const seen_t *seen)
{
    const storage_terms_t *o;
    uint32_t leaves;
    uint32_t owed;
    bool deaf = BRIDGE_CUT(observer_told);
    bool blank = BRIDGE_CUT(leave_values);

    for (uint32_t i = 0; i < r->observer_count; i++) {
        o = r->observers[i];
        owed = get_owed(r, o, seen);
        leaves = owed & BRIDGE_ON_LEAVE;
        for (uint32_t k = 0; leaves && k < o->count; k++)
            r->olds[k] = set_has(seen->before, o->type[k]) ? get_value(r,
                (uint32_t)seen->id, r->types[o->type[k]]) : 0;
        if ((owed != 0) & !deaf)
            o->heard(o->ctx, seen->id, (enum bridge_event)owed,
                ((leaves != 0) & !blank) ? r->olds : nullptr);
    }
}

#endif
