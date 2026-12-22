/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_delta.h"
#include "storage_space_marks.h"

static uint32_t merge_run(delta_merge_t *m, const uint8_t *base,
    uint32_t done, uint32_t use)
{
    uint32_t first = image_u32(m->d);
    uint32_t count = image_u32(m->d);
    uint64_t from = (uint64_t)first * SHARE_CHUNK;
    uint64_t to = (uint64_t)(first + (uint64_t)count) * SHARE_CHUNK;

    to = to < use ? to : use;
    if (!image_check(m->d, count && from >= done && from < use, "a run of "
        "a share of the delta is empty, out of its order, or past its use"))
        return (use);
    image_put(m->o, base + done, from - done);
    delta_copy(m->d, m->o, to - from);
    (void)image_take(m->d, (8u - (to - from) % 8u) % 8u);
    return ((uint32_t)to);
}

static const uint8_t *take_same(delta_merge_t *m, uint64_t n)
{
    const uint8_t *at = image_take(m->d, n);
    const uint8_t *was = image_take(m->b, n);

    if (!image_check(m->d, at && was && !memcmp(at, was, n), "a share of "
        "the delta differs from its image"))
        return (nullptr);
    return (at);
}

static void merge_range(delta_merge_t *m, const uint32_t *head, uint32_t i)
{
    const uint8_t *range = take_same(m, 8);
    uint32_t v[2] = {};
    uint32_t use;
    uint32_t done = 0;
    const uint8_t *base;

    memmove(v, range ? range : (const uint8_t *)v, 8);
    use = share_use(i, head, v);
    image_put(m->o, v, 8);
    base = image_take(m->b, (use + 7ull) & ~7ull);
    v[0] = image_u32(m->d);
    if (!image_check(m->d, range && base && !image_u32(m->d), "a range of "
        "a share of the delta is not in its image, or its runs are not "
        "followed by 0"))
        return;
    for (uint32_t k = 0; k < v[0] && !m->d->why; k++)
        done = merge_run(m, base, done, use);
    image_put(m->o, base + done, use - done);
    image_put_zero(m->o, (8u - use % 8u) % 8u);
}

static void merge_share(delta_merge_t *m)
{
    const uint8_t *at = take_same(m, 16);
    uint32_t head[4] = {};

    if (!at)
        return;
    memcpy(head, at, 16);
    image_put(m->o, head, 16);
    for (uint32_t i = 0; i < head[0] && !m->d->why; i++)
        merge_range(m, head, i);
}

void storage_merge_shares_part(delta_merge_t *m)
{
    while (m->d->pos < m->d->end && !m->d->why)
        merge_share(m);
}
