/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_TABLE_H
    #define BRIDGE_SRC_STORAGE_TABLE_H

    #include "bridge_cut.h"
    #include "storage_set.h"
    #include "storage_sets.h"
    #include "storage_row_stamp.h"

static inline void touch(storage_t *r, uint32_t t, bool columns)
{
    r->tables[t].reshaped |= columns;
    stamp_rows(r, t);
    if (r->tables[t].touched)
        return;
    r->tables[t].touched = true;
    r->dirty[r->dirty_count] = t;
    r->dirty_count++;
}

static inline uint32_t find_table(const storage_t *r, const uint64_t *set)
{
    uint32_t i = hash_set(r, set);

    while (r->hash[i] && !set_is_same(r, get_set(r, r->hash[i]), set))
        i = (i + 1) & (r->hash_room - 1);
    return (r->hash[i]);
}

static inline bool terms_match(const storage_terms_t *t, const uint64_t *set)
{
    bool owed = false;
    bool carried;
    bool loose = BRIDGE_CUT(match_and);

    for (uint32_t i = 0; i < t->count; i++) {
        carried = set_has(set, t->type[i]);
        if (t->oper[i] == BRIDGE_OR) {
            owed = (!i || t->oper[i - 1] != BRIDGE_OR || owed) && !carried;
            continue;
        }
        if (owed)
            return (false);
        if ((t->oper[i] == BRIDGE_AND && !carried) & !(loose & (i != 0)))
            return (false);
        if (t->oper[i] == BRIDGE_NOT && carried)
            return (false);
    }
    return (!owed);
}

static inline bool terms_read(const storage_t *r, const storage_terms_t *s,
    uint32_t t)
{
    uint32_t i = 0;

    if (!terms_match(s, get_set(r, t)))
        return (false);
    if (!r->tables[t].set)
        return (true);
    while (i < s->count && s->oper[i] != BRIDGE_AND)
        i++;
    return (i < s->count);
}

static inline uint32_t find_set_slot(const storage_t *r, const uint64_t *set)
{
    uint32_t slot = 0;

    while (slot < r->set_room) {
        if (r->set_type[slot] && set_has(set, r->set_type[slot]->id))
            return (slot);
        slot++;
    }
    return (slot);
}

#endif
