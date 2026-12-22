/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_delta.h"

static void put_base(delta_merge_t *m, uint64_t from, uint64_t have,
    uint64_t want)
{
    const uint8_t *at = have && !m->d->why ? delta_at(m->b, from, have)
        : nullptr;

    if (at)
        image_put(m->o, at, have);
    if (!m->d->why && (at || !have))
        image_put_zero(m->o, want - have);
}

static void put_slots(delta_merge_t *m, uint32_t high, uint32_t runs)
{
    const uint8_t *head;
    uint32_t at = 1;
    uint32_t v[2];

    for (uint32_t k = 0; k <= runs && !m->d->why; k++) {
        head = k < runs ? image_take(m->d, 8) : nullptr;
        memcpy(v, head ? (const void *)head : (uint32_t[2]){ high, 0 }, 8);
        if (image_check(m->d, v[0] >= at && v[0] <= high && v[1] <= high
            - v[0], "a run of references of the delta is out of its order "
            "or past its pool") && image_check(m->d, v[0] == at || v[0]
            <= m->was, "the delta leaves out a reference that its image "
            "does not hold"))
            put_base(m, m->base + 16u + 32ull * (at - 1u), 32ull * (v[0]
                - at), 32ull * (v[0] - at));
        if (k < runs)
            delta_copy(m->d, m->o, 32ull * v[1]);
        at = v[0] + v[1];
    }
}

static void put_head_page(delta_merge_t *m, uint32_t page, uint32_t part,
    uint64_t heads)
{
    uint32_t first = page * STAMP_PAGE;
    uint32_t n = m->top - first < STAMP_PAGE ? m->top - first : STAMP_PAGE;
    uint32_t k = first < m->had ? m->had - first : 0;
    const uint8_t *at = m->left ? delta_at(m->d, m->cur, 8) : nullptr;
    uint32_t v[2] = { UINT32_MAX };

    if (at)
        memcpy(v, at, 8);
    if (v[0] == page && image_check(m->d, !v[1], "a pad byte is not 0")
        && delta_at(m->d, m->cur, 8u + 8ull * n)) {
        image_put(m->o, at + 8u + 4ull * n * part, 4ull * n);
        m->cur += 8u + 8ull * n;
        m->left--;
        return;
    }
    k = k < n ? k : n;
    put_base(m, heads + 4ull * ((uint64_t)m->had * part + first), 4ull * k,
        4ull * n);
}

static void put_heads(delta_merge_t *m, uint32_t pages, uint64_t heads)
{
    uint64_t first = m->d->pos;

    for (uint32_t part = 0; part < 2; part++) {
        m->cur = first;
        m->left = pages;
        for (uint32_t p = 0; (uint64_t)p * STAMP_PAGE < m->top
            && !m->d->why; p++)
            put_head_page(m, p, part, heads);
    }
    if (image_check(m->d, !m->left, "a page of the references of the delta "
        "is out of its order or past its index"))
        m->d->pos = m->cur;
}

void storage_merge_refs(delta_merge_t *m)
{
    const uint8_t *h = delta_at(m->d, m->d->pos, 16);
    const uint8_t *b = delta_at(m->b, m->b->pos, 4);
    uint32_t v[6] = {};

    if (h)
        memcpy(v, h, 16);
    if (h && b && !v[3])
        delta_copy(m->d, m->o, m->d->end - m->d->pos);
    if (!h || !b || !v[3] || !image_check(m->d, v[3] == 1u, "the "
        "references of the delta are neither whole nor in parts"))
        return;
    h = image_take(m->d, 24);
    if (h)
        memcpy(v, h, 24);
    memcpy(&m->was, b, 4);
    m->base = m->b->pos;
    image_put(m->o, v, 12);
    image_put_u32(m->o, 0);
    put_slots(m, v[0], v[4]);
    put_heads(m, v[5], m->base + 16u + 32ull * (m->was ? m->was - 1u : 0u));
}
