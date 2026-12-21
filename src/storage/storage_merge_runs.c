/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_delta.h"
#include "storage_marks.h"

static void put_zeros(image_out_t *o, uint64_t n)
{
    while (n >= 8) {
        image_put_zero(o, 8);
        n -= 8;
    }
    image_put_zero(o, n);
}

static void put_base(delta_merge_t *m, const uint8_t *base, uint32_t size,
    const uint32_t *span)
{
    uint32_t end = span[1] < m->was ? span[1] : m->was;
    uint32_t zero = span[0] > m->was ? span[0] : m->was;

    if (span[0] < end)
        image_put(m->o, base + (uint64_t)size * span[0],
            (uint64_t)size * (end - span[0]));
    if (zero < span[1])
        put_zeros(m->o, (uint64_t)size * (span[1] - zero));
}

static bool is_run_fit(delta_merge_t *m, uint32_t first, uint32_t count,
    uint32_t after)
{
    return (image_check(m->d, count && first >= after
        && (uint64_t)first + count <= m->rows, "a run of the delta is out of "
        "its order or past the rows of its table"));
}

static void copy_run(delta_merge_t *m, uint32_t size, uint32_t count,
    bool toggle)
{
    uint64_t len = (uint64_t)size * count;

    if (toggle)
        (void)image_take(m->d, mark_align(count));
    delta_copy(m->d, m->o, len);
    image_pad(m->d, mark_align(len) - len);
}

void storage_merge_bytes(delta_merge_t *m, const uint8_t *base,
    uint32_t size, bool toggle)
{
    uint32_t span[2] = {};
    uint32_t count;
    uint64_t len = (uint64_t)size * m->rows;

    for (uint32_t k = 0; k < m->runs && !m->d->why; k++) {
        span[1] = image_u32(m->d);
        count = image_u32(m->d);
        if (!is_run_fit(m, span[1], count, span[0]))
            return;
        put_base(m, base, size, span);
        copy_run(m, size, count, toggle);
        span[0] = span[1] + count;
    }
    span[1] = m->rows;
    put_base(m, base, size, span);
    image_put_zero(m->o, mark_align(len) - len);
}
