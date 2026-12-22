/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "marks.h"

static uint32_t raw_q;
static uint32_t walk_q;

static uint32_t count_of(uint32_t table)
{
    uint32_t base = acc_get_own_32(BRIDGE_HEADER(column_base)
        + 4u * (table * BRIDGE_HEADER(types) + marks_slot[MARKS_T]));

    return (acc_get_shared_32(base - 12u));
}

void marks_flip(uint32_t q)
{
    uint32_t span;
    uint32_t table;
    uint32_t at;
    uint64_t word;

    for (uint32_t s = 0; s < bridge_get_span_count(q); s++) {
        span = bridge_get_span(q, s);
        table = bridge_get_span_table(span);
        for (uint32_t r = 0; r < bridge_get_rows(span); r++) {
            at = acc_get_toggle_bits(marks_slot[MARKS_T], table, r);
            word = acc_get_shared_64(at) ^ ((uint64_t)1 << (r & 63u));
            memcpy(test_get_table()->shared_base + at, &word, sizeof(word));
        }
    }
}

BRIDGE_EXPORT(raw) int raw(void)
{
    marks_flip(raw_q);
    return (0);
}

static uint32_t walk_table(uint32_t span)
{
    uint32_t table = bridge_get_span_table(span);
    uint32_t rows = bridge_get_rows(span);
    uint32_t count = count_of(table);
    uint32_t on = 0;

    if (count == 0 || count == rows)
        return (count);
    for (uint32_t r = 0; r < rows; r++)
        on += (uint32_t)bridge_is_on(marks_slot[MARKS_T], table, r);
    return (on);
}

void marks_walk(uint32_t q)
{
    uint32_t count = 0;
    uint32_t on = 0;
    uint32_t span;

    for (uint32_t s = 0; s < bridge_get_span_count(q); s++) {
        span = bridge_get_span(q, s);
        count += count_of(bridge_get_span_table(span));
        on += walk_table(span);
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "walk: count, on", count, on);
}

BRIDGE_EXPORT(walk) int walk(void)
{
    marks_walk(walk_q);
    return (0);
}

void marks_add_raw(void)
{
    bridge_term_t t = { marks_slot[MARKS_T], BRIDGE_READ, BRIDGE_AND, 0 };

    raw_q = BRIDGE_ADD_SYSTEM("raw", "raw", &t, 1, nullptr, 0, nullptr, 0);
    walk_q = BRIDGE_ADD_SYSTEM("walk", "walk", &t, 1, nullptr, 0, nullptr,
        0);
}
