/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage.h"
#include "storage_list.h"
#include "storage_read.h"

static const char *const SYSTEM_TEXTS[2] = {
    "a system breaks a rule of the systems",
    "a system matches more tables than [budget] tables"
};

static void read_matched(storage_t *r, image_in_t *in, storage_terms_t *s)
{
    uint32_t count = image_u32(in);
    uint32_t flags = image_u32(in);
    bool cut = BRIDGE_CUT(storage_match_told);
    uint32_t t;

    if (!image_check(in, count <= r->table_room + 1u, SYSTEM_TEXTS[1])
        || !image_check(in, !(flags & ~2u) && (!in->write || s || !count),
            SYSTEM_TEXTS[cut]))
        return;
    for (uint32_t i = 0; i < count && !in->why; i++) {
        t = image_u32(in);
        if (image_check(in, t && t <= r->table_room, "a system matches a "
            "table outside the tables") && in->write)
            s->list[i] = t;
    }
    image_pad(in, count % 2u * 4u);
    if (!in->write || !s)
        return;
    s->matched = count;
    s->lead_rows = flags >> 1 & 1u;
}

static void read_system(storage_t *r, image_in_t *in, bridge_system_t *s)
{
    uint32_t flags = image_u32(in);
    uint32_t seen = image_u32(in);
    uint64_t failures = image_u64(in);

    if (!image_check(in, flags <= 3u && failures <= INT64_MAX,
        SYSTEM_TEXTS[0]))
        return;
    read_matched(r, in, in->write ? s->matched : nullptr);
    if (!in->write)
        return;
    s->off = flags & 1u;
    s->ran = flags >> 1 & 1u;
    s->seen = seen;
    s->failures = (int64_t)failures;
}

void storage_restore_systems(storage_t *r, image_in_t *in)
{
    for (uint32_t i = 0; i < r->w->system_count && !in->why; i++)
        read_system(r, in, r->w->systems[i]);
}

static uint32_t read_message(storage_t *r, image_in_t *in, uint32_t at,
    uint32_t used)
{
    uint32_t id = image_u32(in);
    uint32_t size = image_u32(in);
    const storage_type_t *type = id < r->type_room ? r->types[id] : nullptr;
    uint64_t end = (uint64_t)at + MESSAGE_HEAD + ((size + 7ull) & ~7ull);

    if (!image_check(in, (id == UINT32_MAX || (type && type->kept
        == BRIDGE_MESSAGE && size == type->size)) && end <= used, "a "
        "message breaks a rule of the messages"))
        return (0);
    if (in->write) {
        memcpy(r->w->messages + at, &id, 4);
        memcpy(r->w->messages + at + 4, &size, 4);
        memset(r->w->messages + at + MESSAGE_HEAD + size, 0, end - at
            - MESSAGE_HEAD - size);
    }
    image_get(in, r->w->messages + at + MESSAGE_HEAD, size);
    image_pad(in, (8u - size % 8u) % 8u);
    return ((uint32_t)(end - at));
}

void storage_restore_messages(storage_t *r, image_in_t *in)
{
    bridge_world_t *w = r->w;
    uint32_t used = image_u32(in);
    uint32_t fresh = image_u32(in);
    uint32_t at = 0;
    uint32_t size = 1;

    if (!image_check(in, used <= w->messages_len && fresh <= 1u, "its "
        "messages are more than [budget] messages"))
        return;
    while (at < used && size && !in->why) {
        size = read_message(r, in, at, used);
        at += size;
    }
    if (!in->write)
        return;
    w->message_used = used;
    w->messages_fresh = fresh;
    w->message_peak = used > w->message_peak ? used : w->message_peak;
}
