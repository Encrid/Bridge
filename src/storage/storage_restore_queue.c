/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "block.h"
#include "storage.h"
#include "storage_read.h"

static bool take_marks(module_t *m, uint32_t count)
{
    uint64_t most = count > m->mark_count ? count : m->mark_count;
    uint64_t want = most + m->system_count + m->observer_count + 1;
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

static uint32_t walk_changes(const storage_t *r, module_t *m, image_in_t *in,
    const uint8_t *marks)
{
    uint32_t count;
    uint32_t at = 0;
    uint32_t size = 1;
    uint32_t mark = 0;
    uint32_t k = 0;

    memcpy(&count, marks - 4, 4);
    while (at < in->last && size && !in->why) {
        if (k < count)
            memcpy(&mark, marks + 16u * k + 8u, 4);
        k += k < count && mark == at;
        size = storage_restore_change(r, m, in, at);
        at += size;
    }
    return (k);
}

void storage_restore_queue(const storage_t *r, module_t *m, image_in_t *in)
{
    uint32_t len = image_u32(in);
    uint32_t count = image_u32(in);
    const uint8_t *marks = in->at + in->pos;

    if (!image_check(in, len <= m->queue_room && !len == !count && 16ull
        * count <= in->end - in->pos, "a queue is longer than its room")
        || !image_check_room(in, take_marks(m, count), "there is no memory "
            "for the marks of a queue"))
        return;
    read_marks(m, in, count, len);
    in->last = len;
    if (!image_check(in, walk_changes(r, m, in, marks) == count || in->why,
        "a mark of a queue is not at the start of a change") || !in->write)
        return;
    m->queue_len = len;
    m->mark_count = count;
    m->mark_at = 0;
    block_write_room(m);
}
