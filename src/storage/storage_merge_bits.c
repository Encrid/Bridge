/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_delta.h"
#include "storage_marks.h"

static void read_bit_run(bit_runs_t *b)
{
    uint32_t count;

    b->first = image_u32(&b->d);
    count = image_u32(&b->d);
    b->end = b->first + count;
    b->bits = image_take(&b->d, mark_align(count));
    (void)image_take(&b->d, mark_align((uint64_t)b->size * count));
    b->left--;
    if (b->d.why)
        b->left = 0;
}

static uint64_t get_bit(bit_runs_t *b, const uint8_t *base, uint32_t was,
    uint32_t i)
{
    uint64_t word;

    while (b->left && i >= b->end)
        read_bit_run(b);
    if (b->bits && i >= b->first && i < b->end)
        return (b->bits[i - b->first] & 1u);
    if (i >= was + BRIDGE_CUT(bits_past))
        return (0);
    memcpy(&word, base + 8u * (i / 64u), 8);
    return (word >> (i % 64u) & 1u);
}

void storage_merge_bits(delta_merge_t *m, const uint8_t *base,
    uint32_t size)
{
    bit_runs_t b = { .d = *m->d, .left = m->runs, .size = size };
    uint64_t word = 0;

    for (uint32_t i = 0; i < m->rows; i++) {
        word |= get_bit(&b, base, m->was, i) << (i % 64u);
        if (i % 64u == 63u || i + 1u == m->rows) {
            image_put_u64(m->o, word);
            word = 0;
        }
    }
}
