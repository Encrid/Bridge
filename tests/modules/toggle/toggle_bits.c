/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "toggle.h"
#include "reach.h"

uint32_t ntoggle_writing;

#ifdef BIG
uint32_t ntoggle_state = 2463534242u;

static uint32_t draw_number(void)
{
    ntoggle_state ^= ntoggle_state << 13;
    ntoggle_state ^= ntoggle_state >> 17;
    ntoggle_state ^= ntoggle_state << 5;
    return (ntoggle_state);
}

#endif

static void switch_rows([[maybe_unused]] const t_t *column, uint64_t *bits,
    uint32_t count)
{
    uint32_t r = 0;
    bool on;

    while (r < count) {
#ifdef BIG
        on = draw_number() % ON == 0;
#else
        on = column[r].v % 2 != 0;
#endif
        if (on)
            bits[r >> 6] |= (uint64_t)1 << (r & 63);
        else
            bits[r >> 6] &= ~((uint64_t)1 << (r & 63));
        r++;
    }
}

TEST(flicker)
{
    const bridge_query_t *q = test_get_query(api, ntoggle_writing);
    const uint32_t *bases = get_column_bases(api);
    uint32_t types = test_get_header(api)->types;
    const uint32_t *span;
    uint32_t base;
    uint32_t i = 0;

    while (i < q->spans) {
        span = test_get_span(api, q, i, 1);
        base = bases[span[0] * types + ntoggle_t];
        switch_rows((const t_t *)(api->shared_base + base),
            test_get_bits(api, base), test_get_rows(api, span));
        i++;
    }
    return (0);
}

TEST(combine)
{
    const bridge_query_t *q = test_get_query(api, ntoggle_writing);
    const uint32_t *bases = get_column_bases(api);
    uint32_t types = test_get_header(api)->types;
    const uint32_t *span;
    uint64_t *bits;
    uint32_t count;
    uint32_t i = 0;
    uint32_t r;

    while (i < q->spans) {
        span = test_get_span(api, q, i, 1);
        bits = test_get_bits(api, bases[span[0] * types + ntoggle_t]);
        count = test_get_rows(api, span);
        r = 0;
        while (r < count) {
            bits[r >> 6] |= (uint64_t)1 << (r & 63);
            r++;
        }
        i++;
    }
    return (0);
}

TEST(value_a)
{
    t_t value = { 500 };

    TEST_ATTACH(api, ntoggle_ids[2 % COUNT], ntoggle_t, value);
    return (0);
}
