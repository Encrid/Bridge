/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_WRITE_H
    #define BRIDGE_SRC_STORAGE_WRITE_H

    #include "storage_list.h"
    #include "storage_stamp.h"
    #include "storage_value.h"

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

[[gnu::always_inline]] static inline bool is_written_id(const storage_t *r,
    uint64_t id)
{
    uint32_t index = (uint32_t)id;

    if (!index || index >= r->high || r->index[index].table == DEAD)
        return (false);
    if (r->folded[index] & DESTROYED)
        return (false);
    return (r->index[index].generation == (uint32_t)(id >> 32));
}

[[gnu::always_inline]] static inline void write_value(storage_t *r,
    module_t *m, const change_t *ch, const uint8_t *value)
{
    uint32_t index = (uint32_t)ch->id;
    uint8_t folded = index < r->high ? r->folded[index] : 0;
    uint32_t to = 0;

    if (ch->op == CHANGE_SKIPPED || ch->op == CHANGE_CLONE)
        return;
    if (folded & DROPPED
        && r->index[index].generation == (uint32_t)(ch->id >> 32))
        m->left[folded & SHORT ? 1 : 2 * ((folded & SHORT_REFS) != 0)]++;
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
    m->skipped += ch->c->type->kept != BRIDGE_SINGLETON
        && !is_written_id(r, ch->id);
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
