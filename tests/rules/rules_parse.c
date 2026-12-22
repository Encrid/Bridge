/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules.h"

static uint32_t read_u32(rules_bytes_t b, uint64_t at)
{
    uint32_t v = 0;

    if (at + 4 <= (uint64_t)b.len)
        memcpy(&v, b.at + at, 4);
    return (v);
}

bool rules_read_index(rules_bytes_t d, rules_index_t *x)
{
    uint64_t at;
    uint64_t len = rules_section(d, 2, &at);
    uint64_t pos = at + 32;
    uint32_t high = read_u32(d, at + 16);
    uint32_t n;

    *x = (rules_index_t){ .whole = read_u32(d, at + 28),
        .count = read_u32(d, at + 24) };
    at += 16;
    if (at == 16 || len < 16 || x->whole || x->count > RULES_PAGES)
        return (false);
    for (uint32_t i = 0; i < x->count && pos + 8 <= at + len; i++) {
        x->pages[i] = read_u32(d, pos);
        n = high - x->pages[i] * 64u;
        n = x->pages[i] * 64u >= high ? 0 : n < 64u ? n : 64u;
        pos += 8u + (12ull * n + 7u) / 8u * 8u + 16ull * ((n + 63u) / 64u);
    }
    x->rest = pos > at + len ? UINT64_MAX : at + len - pos;
    return (true);
}

bool rules_read_space(rules_bytes_t d, rules_space_t *x)
{
    uint64_t at;
    uint64_t len = rules_section(d, 7, &at);
    uint64_t pos = at + 16;
    uint32_t gaps;

    *x = (rules_space_t){};
    for (uint32_t i = 0; at && i < 3; i++) {
        gaps = read_u32(d, pos);
        x->gaps += gaps;
        pos += 8ull + 8ull * gaps + (i == 1 ? 8u : 0u);
    }
    x->entries = read_u32(d, pos);
    if (!at || pos + 24 > at + 16 + len)
        return (false);
    if (read_u32(d, pos + 8))
        x->entries = read_u32(d, pos + 16);
    x->rest = len - 8ull * x->gaps;
    return (true);
}

static bool same_word(rules_bytes_t was, rules_bytes_t now, uint64_t a,
    uint64_t b)
{
    return (a + 8 <= (uint64_t)was.len && b + 8 <= (uint64_t)now.len
        && !memcmp(was.at + a, now.at + b, 8));
}

bool rules_page_changed(rules_bytes_t was, rules_bytes_t now, uint32_t page)
{
    uint64_t at[2];
    uint64_t high[2];
    uint64_t bits[2];
    uint64_t first = 64ull * page;
    uint64_t low;

    (void)rules_section(was, 2, &at[0]);
    (void)rules_section(now, 2, &at[1]);
    at[0] += 16;
    at[1] += 16;
    high[0] = read_u32(was, at[0]);
    high[1] = read_u32(now, at[1]);
    low = high[0] < high[1] ? high[0] : high[1];
    if (first + 64 > low && high[0] != high[1])
        return (true);
    if (first >= low || memcmp(was.at + at[0] + 8 + 12 * first, now.at
        + at[1] + 8 + 12 * first, 12 * (low - first < 64 ? low - first : 64)))
        return (first < low);
    bits[0] = at[0] + 8 + (12 * high[0] + 7) / 8 * 8 + 8ull * page;
    bits[1] = at[1] + 8 + (12 * high[1] + 7) / 8 * 8 + 8ull * page;
    return (!same_word(was, now, bits[0], bits[1])
        || !same_word(was, now, bits[0] + 8 * ((high[0] + 63) / 64),
            bits[1] + 8 * ((high[1] + 63) / 64)));
}
