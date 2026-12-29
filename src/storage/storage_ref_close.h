/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_REF_CLOSE_H
    #define BRIDGE_SRC_STORAGE_REF_CLOSE_H

    #include "storage_ref.h"

static inline bool is_gone(const storage_t *r, uint32_t index)
{
    return (!(r->folded[index] & DROPPED) && index
        && r->index[index].table == DEAD);
}

static inline bool is_living(const storage_t *r, uint32_t holder)
{
    return ((!holder) | (r->index[holder].table != DEAD));
}

static inline bool is_settled(const storage_t *r, uint32_t entry)
{
    const storage_ref_t *ref = &r->refs[entry];

    return ((ref->type == REF_FREE) | is_alive(r, ref->target));
}

static inline uint32_t count_entries(const storage_t *r, uint32_t holder,
    uint32_t type, uint64_t target)
{
    uint32_t e = r->by_holder[holder];
    uint32_t count = 0;

    while (e) {
        count += r->refs[e].type == type && r->refs[e].target == target;
        e = r->refs[e].h_next;
    }
    return (count);
}

void storage_forget_held(storage_t *r);

void storage_close_doom(storage_t *r, bool left);

void storage_settle_holder(storage_t *r, uint32_t holder);

void storage_doom_holders(storage_t *r, uint32_t target);

void storage_settle_target(storage_t *r, uint32_t index);

void storage_clear_changed(storage_t *r);

void storage_clear_left(storage_t *r);

void storage_doom_left(storage_t *r);

#endif
