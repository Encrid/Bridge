/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_delta.h"

static void merge_region(delta_merge_t *m)
{
    uint32_t count = image_u32(m->d);
    uint32_t used = image_u32(m->d);
    uint32_t was = image_u32(m->b);

    (void)image_u32(m->b);
    (void)image_take(m->b, 8ull * was);
    image_put_u32(m->o, count);
    image_put_u32(m->o, used);
    delta_copy(m->d, m->o, 8ull * count);
}

static uint32_t read_flag(delta_merge_t *m, const char *why)
{
    uint32_t flag = image_u32(m->d);

    if (!image_check(m->d, flag < 2u && !image_u32(m->d), why))
        return (0);
    return (flag);
}

static void merge_heap(delta_merge_t *m)
{
    uint32_t count;
    uint32_t was;

    merge_region(m);
    count = image_u32(m->d);
    image_put_u32(m->o, count);
    delta_copy(m->d, m->o, 4);
    was = image_u32(m->b);
    (void)image_u32(m->b);
    if (read_flag(m, "the head of the heap of the delta is not 0 or 1, "
        "then 0"))
        storage_merge_heap_part(m, was, count);
    else if (!m->d->why) {
        (void)storage_pass_blocks(m->d, m->o, count);
        (void)storage_pass_blocks(m->b, nullptr, was);
    }
}

void storage_merge_space(delta_merge_t *m)
{
    merge_region(m);
    merge_region(m);
    delta_copy(m->d, m->o, 8);
    (void)image_take(m->b, 8);
    merge_heap(m);
    if (m->d->why)
        return;
    if (read_flag(m, "the head of the shares of the delta is not 0 or 1, "
        "then 0"))
        storage_merge_shares_part(m);
    else
        delta_copy(m->d, m->o, m->d->end - m->d->pos);
}
