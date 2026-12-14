/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "storage.h"
#include "storage_read.h"

static bool take_marks(module_t *m, uint32_t count)
{
    uint64_t want = (uint64_t)count + m->system_count + m->observer_count + 1;
    module_mark_t *marks;

    if (want <= m->mark_room)
        return (true);
    marks = realloc(m->marks, (size_t)want * sizeof(*marks));
    if (!marks)
        return (false);
    m->marks = marks;
    m->mark_room = (uint32_t)want;
    return (true);
}

static void read_marks(module_t *m, image_in_t *in, uint32_t count,
    uint32_t len)
{
    module_mark_t mark;
    uint32_t prev = 0;

    for (uint32_t i = 0; i < count; i++) {
        mark.turn = image_u64(in);
        mark.at = image_u32(in);
        image_pad(in, 4);
        if (!image_check(in, mark.at < len && (i ? mark.at > prev
            : !mark.at), "a mark of a queue is out of its order"))
            return;
        prev = mark.at;
        if (in->write)
            m->marks[i] = mark;
    }
}

static void read_queue(const storage_t *r, module_t *m, image_in_t *in)
{
    uint32_t len = image_u32(in);
    uint32_t count = image_u32(in);
    uint32_t at = 0;
    uint32_t size = 1;

    if (!image_check(in, len <= m->queue_room && !len == !count && 16ull
        * count <= in->end - in->pos && take_marks(m, count), "a queue is "
        "longer than its room"))
        return;
    read_marks(m, in, count, len);
    in->last = len;
    while (at < len && size && !in->why) {
        size = storage_restore_change(r, m, in, at);
        at += size;
    }
    if (!in->write)
        return;
    m->queue_len = len;
    m->mark_count = count;
    m->mark_at = 0;
}

static void read_module(storage_t *r, image_in_t *in, module_t *m)
{
    static const uint8_t WIDE[6] = { 0, 0, 1, 1, 0, 0 };
    uint64_t v[6];

    for (uint32_t i = 0; i < 6; i++)
        v[i] = WIDE[i] ? image_u64(in) : image_u32(in);
    if (!image_check(in, !(v[0] & ~29u) && v[1] == m->renewed
        && v[3] <= INT64_MAX && v[4] <= m->id_room && v[5] <= v[4],
        "a module breaks a rule of the modules"))
        return;
    storage_restore_ids(r, in, m, v);
    read_queue(r, m, in);
    if (!in->write)
        return;
    m->working = v[0] & 1u;
    m->stopped = (int)(v[0] >> 2 & 1u);
    m->ids_short = (int)(v[0] >> 3 & 1u);
    m->changed_now = (int)(v[0] >> 4 & 1u);
    m->turn = v[2];
    m->failures = (int64_t)v[3];
}

void storage_restore_modules(storage_t *r, image_in_t *in)
{
    for (module_t *m = r->w->modules; m && !in->why; m = m->next) {
        read_module(r, in, m);
        for (uint32_t i = 0; m->workers && i + 1u < m->split; i++)
            read_module(r, in, m->workers[i]);
    }
}
