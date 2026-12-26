/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stddef.h>

#include "storage_image.h"

static void put_change(const uint8_t *at, image_out_t *o)
{
    change_t ch;
    uint32_t size;

    memcpy(&ch, at, sizeof(ch));
    size = ch.size;
    image_put_u64(o, ch.id);
    image_put_u32(o, ch.c ? ch.c->type->id : UINT32_MAX);
    image_put_u32(o, 0);
    image_put_u32(o, size);
    image_put_u32(o, (uint32_t)ch.op);
    image_put(o, at + sizeof(ch), size);
    image_put_zero(o, (8u - size % 8u) % 8u);
}

static void put_queue(const module_t *m, image_out_t *o)
{
    uint32_t at = 0;
    uint32_t size;

    image_put_u32(o, m->queue_len);
    image_put_u32(o, m->mark_count);
    for (uint32_t i = 0; i < m->mark_count; i++) {
        image_put_u64(o, m->marks[i].turn);
        image_put_u32(o, m->marks[i].at);
        image_put_u32(o, 0);
    }
    while (at < m->queue_len) {
        put_change(m->queue + at, o);
        memcpy(&size, m->queue + at + offsetof(change_t, size), 4);
        at += BRIDGE_CHANGE_BYTES(size);
    }
}

static void put_module(const module_t *m, image_out_t *o)
{
    uint32_t tail = o->delta ? storage_ids_tail(m, o->since) : m->id_count;
    bool part = tail < m->id_count;

    image_put_u32(o, (uint32_t)m->working | (uint32_t)part << 1
        | (uint32_t)(m->stopped != 0) << 2 | (uint32_t)(m->ids_short != 0) << 3
        | (uint32_t)(m->changed_now != 0) << 4);
    image_put_u32(o, m->renewed);
    image_put_u64(o, m->turn);
    image_put_u64(o, (uint64_t)m->failures);
    image_put_u32(o, m->id_count);
    image_put_u32(o, m->id_next);
    if (part) {
        image_put_u32(o, tail);
        image_put_u32(o, 0);
    }
    image_put(o, m->ids + m->id_count - tail, 8ull * tail);
    put_queue(m, o);
}

void storage_image_modules(const storage_t *r, image_out_t *o)
{
    for (const module_t *m = r->w->modules; m; m = m->next) {
        put_module(m, o);
        for (uint32_t i = 0; m->workers && i + 1u < m->split; i++)
            put_module(m->workers[i], o);
    }
}

void storage_image_found(const bridge_world_t *w, image_out_t *o)
{
    bool cut = BRIDGE_CUT(image_asked);
    uint32_t asked;

    for (const module_t *m = w->modules; m; m = m->next) {
        asked = cut ? 0 : m->asked_count;
        image_put_u32(o, m->found_count);
        image_put_u32(o, asked);
        for (uint32_t i = m->declared_count - m->found_count;
            i < m->declared_count + asked; i++)
            image_put_u32(o, m->declared[i]->type->id);
    }
}
