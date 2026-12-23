/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_WRITE_H
    #define BRIDGE_SRC_STORAGE_WRITE_H

    #include "storage_list.h"
    #include "storage_stamp.h"
    #include "storage_tell.h"
    #include "storage_value.h"

    #if (defined(BRIDGE_CUT_RESIZE_GENERATION) \
        || defined(BRIDGE_CUT_RESIZE_DROPPED)) && !defined(BRIDGE_TEST_BUILD)
        #error BRIDGE_CUT_* is for the test build of Bridge only
    #endif
    #ifdef BRIDGE_CUT_RESIZE_GENERATION
constexpr bool FREED = false;
    #else
constexpr bool FREED = true;
    #endif
    #ifdef BRIDGE_CUT_RESIZE_DROPPED
constexpr bool DROPS = false;
    #else
constexpr bool DROPS = true;
    #endif

[[gnu::always_inline]] static inline bool is_written(const storage_t *r,
    const change_t *ch)
{
    uint32_t index = (uint32_t)ch->id;
    uint8_t folded = index < r->high ? r->folded[index] : 0;

    if (ch->op != CHANGE_ATTACH || !(folded & TOUCHED))
        return (false);
    if (folded & (DESTROYED | DROPPED))
        return (false);
    return (r->index[index].generation == (uint32_t)(ch->id >> 32));
}

[[gnu::always_inline]] static inline bool count_dropped(storage_t *r,
    module_t *m, uint64_t id)
{
    uint32_t index = (uint32_t)id;
    uint8_t folded = index < r->high ? r->folded[index] : 0;

    if (!(folded & DROPPED)
        || r->index[index].generation != (uint32_t)(id >> 32))
        return (false);
    m->left[folded & SHORT ? 1 : 2 * ((folded & SHORT_REFS) != 0)]++;
    return (true);
}

[[gnu::always_inline]] static inline void write_value(storage_t *r,
    module_t *m, const change_t *ch, const uint8_t *value)
{
    uint32_t index = (uint32_t)ch->id;
    uint32_t to = 0;

    if (ch->op == CHANGE_SKIPPED || ch->op == CHANGE_CLONE)
        return;
    (void)count_dropped(r, m, ch->id);
    if (is_written(r, ch))
        to = get_value(r, index, ch->c->type);
    if (!to)
        return;
    if (ch->c->type->list_count)
        m->left[3] += storage_put_value(r, ch, value, to);
    else
        copy_bytes(r->w->shared + to, value, ch->size);
    stamp_type(r, r->index[index].table, ch->c->type, r->w->ticks);
}

[[gnu::always_inline]] static inline void apply_resize(storage_t *r,
    module_t *m, const change_t *ch, const uint8_t *value)
{
    uint32_t index = (uint32_t)ch->id;
    bool live = FREED ? is_alive(r, ch->id) : index < r->high
        && r->index[index].generation == (uint32_t)(ch->id >> 32);

    if (ch->c->type->kept != BRIDGE_SINGLETON
        && !(DROPS && count_dropped(r, m, ch->id)))
        m->skipped += (!live || r->folded[index] & DESTROYED)
            && value >= m->queue + m->list_from + sizeof(*ch);
    m->left[3] += storage_resize(r, ch, value);
}

[[gnu::always_inline]] static inline void apply_change(storage_t *r,
    module_t *m, const change_t *ch, const uint8_t *value)
{
    if (ch->op == CHANGE_RESIZE)
        apply_resize(r, m, ch, value);
    else if (ch->op == CHANGE_SEND)
        m->left[4] += storage_send(r, ch, value);
    else
        write_value(r, m, ch, value);
}

#endif
