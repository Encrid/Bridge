/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_size.h"

constexpr uint32_t ROWS = 4;

static bool has_changed(const size_column_t *was, const uint64_t *now,
    uint32_t row, uint8_t bit, const uint8_t *value)
{
    if (row >= was->count || (was->who && was->who[row] != now[row]))
        return (true);
    return (memcmp(was->values + (uint64_t)row * was->size, value, was->size)
        || (was->bits && bit != (was->bits[row / 8u] >> row % 8u & 1u)));
}

int64_t size_find_same(uint32_t *run, uint32_t runs,
    const size_column_t *was, const uint64_t *now)
{
    for (; runs; runs--) {
        const uint8_t *bits = (const uint8_t *)(run + 2);
        const uint8_t *values = bits + (was->bits ? (run[1] + 7ull) / 8u * 8u
            : 0);

        for (uint32_t i = 0; i < run[1]; i++)
            if (!has_changed(was, now, run[0] + i, was->bits ? bits[i] : 0,
                values + (uint64_t)i * was->size))
                return (run[0] + i);
        run = spoil_next_run(run, was->size, was->bits);
    }
    return (-1);
}

/* Finds a table in an image. False if the image ends in a table. */
static bool find_table(rules_bytes_t b, const spoil_kinds_t *k, uint32_t id,
    spoil_rows_t *x)
{
    rules_read_t r = rules_open_section(b, ROWS);
    uint32_t n[2];

    *x = (spoil_rows_t){};
    for (rules_read_words(&r, n); !r.past && n[0]; n[0]--) {
        spoil_read_rows(&r, k, x);
        if (!r.past && x->at[0] == id)
            return (true);
        *x = (spoil_rows_t){};
    }
    return (!r.past);
}

/* A column of a whole table. It has no row if the table does not hold it. */
static size_column_t get_column(const spoil_rows_t *x, const spoil_kinds_t *k,
    uint32_t id)
{
    const uint32_t *at = x->column[id];
    size_column_t c = { .size = k->size[id] };

    if (!at)
        return (c);
    c.who = (const void *)x->who;
    c.count = x->at[1];
    c.values = (const uint8_t *)(at + 2);
    if (k->kept[id] != BRIDGE_TOGGLE)
        return (c);
    c.bits = c.values;
    c.values += (c.count + 63ull) / 64u * 8u;
    return (c);
}

static bool has_same_columns(const spoil_rows_t *a, const spoil_rows_t *b)
{
    for (uint32_t i = 0; i < SPOIL_IDS; i++)
        if (!a->column[i] != !b->column[i])
            return (false);
    return (true);
}

/* Reads the part of 1 table, or a whole one that the image did not hold. */
static bool check_table(const rules_bytes_t b[3], const spoil_kinds_t *k,
    rules_read_t *d, char *why, size_t room)
{
    static spoil_rows_t x[3];
    size_column_t was = { .size = 8 };
    const uint64_t *now;
    int64_t same = -1;

    spoil_read_rows(d, k, &x[1]);
    snprintf(why, room, "the rows end in a table");
    if (d->past || !find_table(b[0], k, x[1].at[0], &x[0])
        || !find_table(b[2], k, x[1].at[0], &x[2]))
        return (false);
    if (!x[1].at[3]) {
        snprintf(why, room, "table %u comes whole, and the image holds it",
            x[1].at[0]);
        return (!x[0].at || !x[0].at[1] || !has_same_columns(&x[0], &x[1]));
    }
    now = (const void *)x[2].who;
    was.values = (const void *)x[0].who;
    was.count = x[0].at ? x[0].at[1] : 0;
    same = size_find_same(x[1].who + 2, x[1].who[0], &was, now);
    snprintf(why, room, "row %lld of table %u is the same entity", (long long)
        same, x[1].at[0]);
    for (uint32_t id = 0; same < 0 && id < SPOIL_IDS; id++) {
        uint32_t *run = x[1].column[id];

        if (!run)
            continue;
        was = get_column(&x[0], k, id);
        same = run[1] ? size_find_same(run + 2, run[1], &was, now) : 0;
        snprintf(why, room, "row %lld of table %u has the same value of type "
            "%u", (long long)same, x[1].at[0], id);
    }
    return (same < 0);
}

/*
** A row of a delta is another entity than in the image that the delta
** follows, and a value of a column is another one, or its entity is.
*/
bool size_check_rows(const rules_bytes_t b[3], char *why, size_t room)
{
    static spoil_kinds_t k;
    rules_read_t d = rules_open_section(b[1], ROWS);
    uint32_t n[2];

    spoil_read_kinds(b[0], &k);
    (void)rules_read_words(&d, n);
    for (uint32_t i = 0; i < n[0]; i++)
        if (!check_table(b, &k, &d, why, room))
            return (false);
    snprintf(why, room, "%llu bytes follow the tables", (unsigned long long)
        d.left);
    return (!d.left && !d.past);
}
