/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules.h"

/* A page has 12 bytes for each of its 64 entities, and 2 words of bits. */
bool rules_read_index(rules_bytes_t d, rules_index_t *x)
{
    rules_read_t r = rules_open_section(d, 2);
    uint32_t high[2];
    uint32_t v[2];
    uint32_t n;

    (void)rules_read_words(&r, high);
    (void)rules_read_words(&r, v);
    *x = (rules_index_t){ .count = v[0], .whole = v[1] };
    if (r.past || x->whole || x->count > RULES_PAGES)
        return (false);
    for (uint32_t i = 0; i < x->count && rules_read_words(&r, v); i++) {
        x->pages[i] = v[0];
        n = v[0] < high[0] / 64u ? 64 : v[0] * 64ull < high[0]
            ? high[0] % 64u : 0;
        (void)rules_read(&r, 12ull * n);
        (void)rules_read(&r, n ? 16 : 0);
    }
    x->rest = r.past ? UINT64_MAX : r.left;
    return (true);
}

/* The heap comes after its gaps, whole, or in parts with a head of 2 words. */
bool rules_read_space(rules_bytes_t d, rules_space_t *x)
{
    rules_read_t r = rules_open_section(d, 7);
    const uint64_t len = r.left;
    uint32_t v[2];

    *x = (rules_space_t){};
    for (uint32_t i = 0; i < 3 && rules_read_words(&r, v); i++) {
        x->gaps += v[0];
        (void)rules_read(&r, 8ull * v[0] + (i == 1 ? 8 : 0));
    }
    (void)rules_read_words(&r, v);
    x->entries = v[0];
    if (rules_read_words(&r, v) && v[0]) {
        (void)rules_read_words(&r, v);
        x->entries = v[0];
    }
    x->rest = len - 8ull * x->gaps;
    return (!r.past);
}

bool rules_page_changed(rules_bytes_t was, rules_bytes_t now, uint32_t page)
{
    const uint32_t *x[2] = { (const void *)rules_open_section(was, 2).at,
        (const void *)rules_open_section(now, 2).at };
    const uint32_t *bits[2];
    const uint32_t first = 64u * page;
    const uint32_t low = *x[0] < *x[1] ? *x[0] : *x[1];
    bool changed = first + 64 > low && *x[0] != *x[1];

    if (changed || first >= low)
        return (changed);
    changed = memcmp(x[0] + 2 + 3ull * first, x[1] + 2 + 3ull * first,
        12ull * (low - first < 64 ? low - first : 64));
    for (uint32_t i = 0; i < 2; i++) {
        for (uint32_t k = 0; k < 2; k++)
            bits[k] = x[k] + 2 + (3ull * *x[k] + 1u) / 2u * 2u + 2 * page
                + i * ((*x[k] + 63u) / 64u * 2u);
        changed |= memcmp(bits[0], bits[1], 8);
    }
    return (changed);
}
