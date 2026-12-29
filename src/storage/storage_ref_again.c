/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage_ref_close.h"

static void doom_word(storage_t *r, uint32_t w)
{
    uint64_t bits = r->left_bits[w];
    uint32_t index;

    r->left_bits[w] = 0;
    while (bits) {
        index = w * 64 + (uint32_t)__builtin_ctzll(bits);
        if (index && index < r->high && is_living(r, index)
            && !is_husk(r, index))
            storage_settle_holder(r, index);
        bits &= bits - 1;
    }
}

void storage_doom_left(storage_t *r)
{
    if (!r->left)
        return;
    r->left = false;
    for (uint32_t w = 0; w * 64 < r->high; w++)
        doom_word(r, w);
}

void storage_seek_left(storage_t *r)
{
    r->left = r->refs != nullptr;
    if (r->left)
        memset(r->left_bits, 0xff, 8u * (size_t)r->bit_words);
}
