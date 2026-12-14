/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"
#include "storage_list.h"

static void put_matched(const storage_terms_t *s, image_out_t *o)
{
    uint32_t matched = s ? s->matched : 0;

    image_put_u32(o, matched);
    image_put_u32(o, s ? (uint32_t)s->changed | (uint32_t)s->lead_rows << 1
        : 0);
    if (matched)
        image_put(o, s->list, 4ull * matched);
    image_put_zero(o, matched % 2u * 4u);
}

static void put_system(const bridge_system_t *s, image_out_t *o)
{
    uint32_t flags = (uint32_t)s->off | (uint32_t)s->ran << 1
        | (uint32_t)(s->parked != 0) << 2;

    image_put_u32(o, flags);
    image_put_u32(o, s->seen);
    image_put_u64(o, (uint64_t)s->failures);
    put_matched(s->matched, o);
}

void storage_image_systems(const storage_t *r, image_out_t *o)
{
    const bridge_world_t *w = r->w;

    for (uint32_t i = 0; i < w->system_count; i++)
        put_system(w->systems[i], o);
}

void storage_image_messages(const storage_t *r, image_out_t *o)
{
    const bridge_world_t *w = r->w;
    uint32_t at = 0;
    uint32_t size;

    image_put_u32(o, w->message_used);
    image_put_u32(o, w->messages_fresh);
    while (at < w->message_used) {
        memcpy(&size, w->messages + at + 4, 4);
        image_put(o, w->messages + at, MESSAGE_HEAD + (uint64_t)size);
        image_put_zero(o, (8u - size % 8u) % 8u);
        at += MESSAGE_HEAD + ((size + 7u) & ~7u);
    }
}
