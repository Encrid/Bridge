/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_delta.h"
#include "storage_space_marks.h"

uint32_t storage_pass_blocks(image_in_t *in, image_out_t *o, uint32_t n)
{
    const uint8_t *head;
    uint32_t len = 0;
    uint32_t k = 0;

    for (; k < n && !in->why; k++) {
        head = image_take(in, 24);
        if (head)
            memcpy(&len, head + 4, 4);
        if (head && o)
            image_put(o, head, 24);
        if (o)
            delta_copy(in, o, len);
        else
            (void)image_take(in, len);
    }
    return (k);
}

static void pass_base(delta_merge_t *m, uint32_t below, bool keep)
{
    while (m->left && !m->b->why && delta_peek(m->b) < below) {
        m->rows += storage_pass_blocks(m->b, keep ? m->o : nullptr, 1)
            * keep;
        m->left--;
    }
}

static void put_block(delta_merge_t *m, const uint32_t *v)
{
    bool match = m->left && delta_peek(m->b) == v[1] && !m->b->why;
    const uint8_t *at = match ? delta_at(m->b, m->b->pos + 4, 4) : nullptr;
    uint32_t len = 0;

    if (at)
        memcpy(&len, at, 4);
    if (!image_check(m->d, v[6] || (match && len == v[2]), "an entry of "
        "the heap of the delta holds no bytes, and the image holds no "
        "block of its place and length"))
        return;
    image_put(m->o, v + 1, 8);
    image_put(m->o, v + 4, 8);
    image_put_u32(m->o, v[3]);
    image_put_u32(m->o, 0);
    if (match)
        (void)image_take(m->b, 24u + (v[6] ? len : 0u));
    m->left -= match;
    delta_copy(v[6] ? m->d : m->b, m->o, v[2]);
    m->rows++;
}

static void merge_entry(delta_merge_t *m)
{
    const uint8_t *e = image_take(m->d, 32);
    uint32_t v[8] = {};

    if (e)
        memcpy(v, e, 32);
    if (!image_check(m->d, e && v[0] >= m->cur && v[1] > v[0] && v[6] < 2u
        && !v[7] && !(v[2] % HEAP_STEP) && (v[1] != HEAP_TAIL || !v[2]),
        "an entry of the heap of the delta is out of its order, or its "
        "length or its flag is wrong"))
        return;
    m->cur = v[1];
    pass_base(m, v[0] + 1u, true);
    pass_base(m, v[1], false);
    if (v[1] == HEAP_TAIL)
        pass_base(m, HEAP_TAIL, false);
    if (v[1] == HEAP_TAIL)
        m->left = 0;
    else
        put_block(m, v);
}

void storage_merge_heap_part(delta_merge_t *m, uint32_t was, uint32_t count)
{
    uint32_t n = image_u32(m->d);

    m->left = was;
    m->rows = 0;
    m->cur = 0;
    if (!image_check(m->d, !image_u32(m->d), "the head of the heap of the "
        "delta is not its count, then 0"))
        return;
    for (uint32_t k = 0; k < n && !m->d->why; k++)
        merge_entry(m);
    m->rows += storage_pass_blocks(m->b, m->o, m->left);
    (void)image_check(m->d, m->rows == count, "the heap of the delta and its "
        "image join to another count of blocks than the delta states");
}
