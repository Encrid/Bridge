/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_delta.h"

static uint64_t part_at(uint32_t n, uint32_t part)
{
    uint64_t at = 8u + (12ull * n + 7u) / 8u * 8u;

    if (!part)
        return (8);
    return (at + 8ull * ((n + 63u) / 64u) * (part - 1u));
}

static uint64_t base_at(const delta_merge_t *m, uint32_t first,
    uint32_t part)
{
    uint64_t at = m->base + 8u + (12ull * m->had + 7u) / 8u * 8u + first / 8u;

    if (!part)
        return (m->base + 8u + 12ull * first);
    return (at + 8ull * ((m->had + 63u) / 64u) * (part - 1u));
}

static void put_page(delta_merge_t *m, uint32_t page, uint32_t part)
{
    uint32_t first = page * STAMP_PAGE;
    uint32_t n = m->high - first < STAMP_PAGE ? m->high - first : STAMP_PAGE;
    uint64_t len = part ? 8ull * ((n + 63u) / 64u) : 12ull * n;
    const uint8_t *head = m->left ? delta_at(m->d, m->cur, 8) : nullptr;
    const uint8_t *at = nullptr;
    uint32_t v[2] = {};

    if (head)
        memcpy(v, head, 8);
    if (head && v[0] == page && image_check(m->d, !v[1], "a pad byte is "
        "not 0") && delta_at(m->d, m->cur, part_at(n, 3))) {
        at = head + part_at(n, part);
        m->cur += part_at(n, 3);
        m->left--;
    } else if (image_check(m->d, first + n <= m->had, "the delta leaves "
        "out a page that its image does not hold"))
        at = delta_at(m->b, base_at(m, first, part), len);
    if (at)
        image_put(m->o, at, len);
}

static void put_parts(delta_merge_t *m, uint32_t pages, uint32_t count,
    uint32_t whole)
{
    uint64_t first = m->d->pos;

    if (whole) {
        delta_copy(m->d, m->o, (12ull * m->high + 7u) / 8u * 8u
            + 16ull * ((m->high + 63u) / 64u));
        return;
    }
    for (uint32_t part = 0; part < 3; part++) {
        m->cur = first;
        m->left = count;
        for (uint32_t p = 0; p < pages && !m->d->why; p++)
            put_page(m, p, part);
        if (!part)
            image_put_zero(m->o, (8u - 12ull * m->high % 8u) % 8u);
    }
    if (image_check(m->d, !m->left, "a page of the delta is out of its "
        "order or past its index"))
        m->d->pos = m->cur;
}

void storage_merge_index(delta_merge_t *m)
{
    uint32_t pages = 0;
    uint32_t v[2];

    m->high = image_u32(m->d);
    m->top = m->high;
    image_put_u32(m->o, m->high);
    delta_copy(m->d, m->o, 4);
    v[0] = image_u32(m->d);
    v[1] = image_u32(m->d);
    if (m->high <= m->r->w->entities)
        pages = (uint32_t)(((uint64_t)m->high + STAMP_PAGE - 1u)
            / STAMP_PAGE);
    if (!image_check(m->d, m->high <= m->r->w->entities && v[0] <= pages,
        "the delta holds more pages than its entity index")
        || !image_check(m->d, v[1] <= 1u && !(v[1] && v[0]), "the index "
        "of the delta is neither whole nor in pages"))
        return;
    m->base = m->b->pos;
    m->had = image_u32(m->b);
    put_parts(m, pages, v[0], v[1]);
}
