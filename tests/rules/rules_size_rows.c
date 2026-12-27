/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_size.h"

constexpr uint32_t ROWS = 4;

typedef struct {
    uint32_t rows;
    uint32_t count;
    const uint64_t *who;
    size_column_t c[SPOIL_IDS];
} size_table_t;

static bool has_changed(const size_column_t *was, const uint64_t *now,
    uint32_t row, const size_column_t *run, uint32_t i)
{
    if (row >= was->count || (was->who && was->who[row] != now[row]))
        return (true);
    return (memcmp(was->values + (uint64_t)row * was->size, run->values
        + (uint64_t)i * run->size, run->size) || (was->bits
        && run->bits[i] != (was->bits[row / 8u] >> row % 8u & 1u)));
}

/* A run has 1 byte for each bit. */
int64_t size_find_same(size_read_t *d, uint32_t runs,
    const size_column_t *was, const uint64_t *now)
{
    size_column_t run = { .size = was->size };
    uint32_t v[2];

    for (uint32_t k = 0; k < runs && size_words(d, v); k++) {
        run.bits = was->bits ? size_take(d, v[1]) : nullptr;
        run.values = size_take(d, (uint64_t)v[1] * run.size);
        for (uint32_t i = 0; run.values && i < v[1]; i++)
            if (!has_changed(was, now, v[0] + i, &run, i))
                return (v[0] + i);
    }
    return (-1);
}

/* Reads a whole table: its entities, and each of its columns. */
static void read_table(size_read_t *r, const spoil_kinds_t *k,
    const uint32_t head[2], size_table_t *t)
{
    uint32_t v[2];

    *t = (size_table_t){ .rows = head[0], .count = head[1] };
    t->who = (const void *)size_take(r, 8ull * t->rows);
    for (uint32_t i = 0; i < t->count && size_words(r, v); i++) {
        v[0] %= SPOIL_IDS;
        t->c[v[0]] = size_column(r, t->rows, k->size[v[0]], k->kept[v[0]]
            == BRIDGE_TOGGLE);
        t->c[v[0]].who = t->who;
    }
}

/* Finds a table in an image. It has no row if it is not there. */
static void find_table(rules_bytes_t b, const spoil_kinds_t *k, uint32_t id,
    size_table_t *t)
{
    size_read_t r = size_open(b, ROWS);
    uint32_t v[4];
    uint32_t n[2];

    (void)size_words(&r, n);
    for (*t = (size_table_t){}; n[0] && size_words(&r, v)
        && size_words(&r, v + 2); n[0]--) {
        read_table(&r, k, v + 1, t);
        if (v[0] == id)
            return;
        *t = (size_table_t){};
    }
}

static bool has_same_columns(const size_table_t *a, const size_table_t *b)
{
    for (uint32_t i = 0; i < SPOIL_IDS; i++)
        if (!a->c[i].values != !b->c[i].values)
            return (false);
    return (true);
}

/* Reads the part of 1 table, or a whole one that the image did not hold. */
static bool check_table(const rules_bytes_t b[3], const spoil_kinds_t *k,
    size_read_t *d, char *why, size_t room)
{
    static size_table_t was;
    static size_table_t now;
    size_column_t who = { .size = 8 };
    int64_t same = -1;
    uint32_t v[4];
    uint32_t n[2] = {};

    (void)size_words(d, v);
    (void)size_words(d, v + 2);
    find_table(b[0], k, v[0], &was);
    find_table(b[2], k, v[0], &now);
    if (!v[3]) {
        read_table(d, k, v + 1, &now);
        snprintf(why, room, "table %u comes whole, and the image holds it",
            v[0]);
        return (!was.rows || !has_same_columns(&was, &now));
    }
    who.values = (const void *)was.who;
    who.count = was.rows;
    (void)size_words(d, n);
    same = size_find_same(d, n[0], &who, now.who);
    snprintf(why, room, "row %lld of table %u is the same entity", (long long)
        same, v[0]);
    for (uint32_t i = 0; same < 0 && i < v[2] && size_words(d, n); i++) {
        same = n[1] ? size_find_same(d, n[1], &was.c[n[0] % SPOIL_IDS],
            now.who) : 0;
        snprintf(why, room, "row %lld of table %u has the same value of type "
            "%u", (long long)same, v[0], n[0]);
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
    size_read_t d = size_open(b[1], ROWS);
    uint32_t n[2];

    spoil_read_kinds(b[0], &k);
    (void)size_words(&d, n);
    for (uint32_t i = 0; i < n[0]; i++)
        if (!check_table(b, &k, &d, why, room))
            return (false);
    snprintf(why, room, "%llu bytes follow the tables", (unsigned long long)
        d.left);
    return (!d.left);
}
