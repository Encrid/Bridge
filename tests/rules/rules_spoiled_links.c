/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_spoiled.h"

/*
** More wrong facts of an image: the lists that go through its records, the
** order of its records, and the queues of its modules. Each row of the table
** gives the record and the word in it, and what the word gets.
*/
constexpr uint32_t NONE = UINT32_MAX;
constexpr uint32_t STEP = 16;
constexpr uint32_t PAIRS = 64;

/*
** What a word gets: more than it had, the count of the records, a value, or
** other bits.
*/
constexpr uint32_t HIGH = 1u << 16;
constexpr uint32_t ZERO = 1u << 17;
constexpr uint32_t MOST = 1u << 18;
constexpr uint32_t FLIP = 1u << 19;
constexpr uint32_t HEAP = 1u << 18;

enum spoil_table : uint32_t { FULL, GONE, KEPT };
enum spoil_gone : uint32_t { NEXT, ROWS, ENTITY };
enum spoil_op : uint32_t { ATTACH = 2, CLONE = 4, RESIZE = 5, SEND = 6 };

typedef struct {
    bool (*spoil)(rules_bytes_t *b, uint32_t where, uint32_t word,
        uint32_t more);
    uint32_t where;
    uint32_t word;
    uint32_t more;
    const char *text;
} link_t;

static uint32_t change(uint32_t was, uint32_t more, uint32_t high)
{
    if (more == HIGH)
        return (high);
    if (more == ZERO)
        return (0);
    if (more != NONE && more & FLIP)
        return (was ^ (more & ~FLIP));
    return (more == MOST ? NONE - 1u : was + more);
}

/* A word of the first table with 2 rows, that is gone, or that is kept. */
static bool spoil_table(rules_bytes_t *b, uint32_t kind, uint32_t word,
    uint32_t more)
{
    const spoil_list_t *x = spoil_list_tables(*b);
    uint32_t i = 0;
    uint32_t *p;

    while (i < x->count && ((kind == FULL && x->at[i][1] < 2)
        || (kind == GONE && x->at[i][0] & 1u)
        || (kind == KEPT && !(x->at[i][0] & 4u))))
        i++;
    if (i == x->count)
        return (false);
    p = x->at[i];
    p[word] = change(p[word], more, x->head[0]);
    return (true);
}

/* A head of a list of tables. The list is not empty. */
static bool spoil_table_head(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_list_t *x = spoil_list_tables(*b);

    if (!x->count || !x->head[where])
        return (false);
    x->head[word] = change(x->head[word], more, x->head[0]);
    return (true);
}

/*
** The list of the free entities ends after the first one, or its last one is
** a live entity in row 0, so it has the right length and the right end.
*/
static bool spoil_free_list(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *index = spoil_body(*b, 2, &len);
    uint32_t *at = index + 1;
    uint32_t e = 1;

    (void)more;
    if (!where) {
        at = index + 2 + 3ull * index[1] + word;
        e = index[1] && *at ? 0 : index[0];
    } else {
        while (*at && index[2 + 3ull * *at + word])
            at = index + 2 + 3ull * *at + word;
        while (e < index[0] && (!index[2 + 3ull * e]
            || index[2 + 3ull * e] == NONE || index[2 + 3ull * e + word]))
            e++;
    }
    if (!*at || e >= index[0])
        return (false);
    *at = e;
    return (true);
}

/*
** A dead entity is in the bits of the spare ids, or in those of the husks. With
** a word it is the last entity. Its bit lies past the index of the world, so it
** must go when the refused image does.
*/
static bool spoil_dead_bit(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *index = spoil_body(*b, 2, &len);
    uint32_t *bits = index + 2 + (3ull * index[0] + 1u) / 2u * 2u
        + (index[0] + 63ull) / 64u * 2u * where;
    uint32_t e = word ? index[0] - 1 : 1;

    while (!word && e < index[0] && (index[2 + 3ull * e] != NONE
        || bits[e / 32u] & 1u << e % 32u))
        e++;
    if (e == index[0])
        return (false);
    bits[e / 32u] |= more << e % 32u;
    return (true);
}

/* The first row of the first table has an id outside the index. */
static bool spoil_row_id(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint32_t *rows = spoil_body(*b, where, &len);

    if (rows[0])
        rows[word] = change(rows[word], more, high);
    return (rows[0] != 0);
}

/* A word at a fixed place of a section. */
static bool spoil_at(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *body = spoil_body(*b, where, &len);

    body[word] = change(body[word], more, body[0]);
    return (true);
}

/* A word of the pool of the references, from its first entry. */
static bool spoil_ref(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);

    if (refs[0] < 2)
        return (false);
    refs += where ? 4ull + 8ull * (refs[0] - 1u) + (where - 1ull) * high : 4;
    refs[word] = change(refs[word], more,
        spoil_body(*b, SPOIL_REFS, &len)[0]);
    return (true);
}

/*
** The last entry of a target, or of a holder, goes on with the list of another
** one. Each entry is still in 1 list, so only its owner shows it.
*/
static bool spoil_ref_join(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *entry = refs + 4 - 8;
    const uint32_t *heads = refs + 4 + 8ull * (refs[0] - 1u)
        + (size_t)where * high;
    uint32_t at = 0;

    (void)more;
    for (uint32_t e = 1; refs[0] && e < high; e++) {
        if (at && heads[e])
            entry[8ull * at + word] = heads[e];
        if (at && heads[e])
            return (true);
        at = at ? at : heads[e];
        while (at && entry[8ull * at + word])
            at = entry[8ull * at + word];
    }
    return (false);
}

/* 2 entities with 1 reference each, to or from them, have their lists. */
static bool spoil_ref_swap(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    const uint32_t *entry = refs + 4 - 8;
    uint32_t *heads = refs + 4 + 8ull * (refs[0] - 1u) + (size_t)where * high;
    uint32_t first = 0;

    (void)more;
    for (uint32_t e = 1; refs[0] && e < high; e++) {
        if (!heads[e] || entry[8ull * heads[e] + word])
            continue;
        if (first) {
            const uint32_t was = heads[first];

            heads[first] = heads[e];
            heads[e] = was;
            return (true);
        }
        first = e;
    }
    return (false);
}

/*
** An entity with no reference holds the first free entry, or the only entry
** of a target comes after itself.
*/
static bool spoil_ref_ring(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *entry = refs + 4 - 8;
    uint32_t *heads = refs + 4 + 8ull * (refs[0] - 1u) + (size_t)where * high;
    uint32_t e = 1;

    (void)more;
    while (refs[0] && e < high && (where ? heads[e] != 0 : !heads[e]
        || entry[8ull * heads[e] + word]))
        e++;
    if (!refs[0] || e >= high || !refs[1])
        return (false);
    if (where)
        heads[e] = refs[1];
    else
        entry[8ull * heads[e] + word] = heads[e];
    return (true);
}

/* The first entry of a target names another one as the last. */
static bool spoil_ref_last(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *entry = refs + 4 - 8;
    const uint32_t *heads = refs + 4 + 8ull * (refs[0] - 1u);

    (void)where;
    (void)more;
    for (uint32_t e = 1; refs[0] > 2 && e < high; e++)
        if (heads[e]) {
            uint32_t *last = entry + 8ull * heads[e] + word;

            *last = *last == 1 ? 2 : 1;
            return (true);
        }
    return (false);
}

/* A gap of a region reaches the next one, or both have 1 place. */
static bool spoil_gap_pair(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *space = spoil_body(*b, SPOIL_SPACE, &len);
    const uint32_t gaps = spoil_region(&space, where)[0];

    (void)more;
    if (gaps < 2)
        return (false);
    if (word)
        space[3] = space[4] - space[2];
    else
        space[4] = space[2];
    return (true);
}

/* A word of the first block of the heap, or of what is before it. */
static bool spoil_heap_word(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_heap_t h = spoil_heap(*b);

    if (h.count < 2)
        return (false);
    if (where == 1)
        h.block[word] = change(h.block[word], more, h.count);
    else if (where == 2)
        h.block[6u + h.block[1] / 4u] = h.block[0];
    else
        h.block[-1] = change(h.block[-1], more, h.count);
    return (true);
}

/* The arena has another count of ranges. */
static bool spoil_arena_ranges(rules_bytes_t *b, uint32_t where,
    uint32_t word, uint32_t more)
{
    uint64_t len;
    uint32_t *space = spoil_body(*b, SPOIL_SPACE, &len);

    (void)word;
    (void)spoil_region(&space, where);
    space[-2] += more;
    return (true);
}

/* A share takes from a place before its range, or between 2 steps. */
static bool spoil_share_use(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint32_t *share = spoil_find_share(*b);

    (void)where;
    (void)word;
    if (!share || share[1] != share[0] || share[0] != 1)
        return (false);
    share[2] = more ? share[4] - more : share[2];
    share[3] = more ? share[5] + more : share[3] + 8u;
    return (true);
}

/*
** A range of a share has no bytes, and it is at the place of a range of another
** share, which comes after it in the image or before it. A range with no bytes
** overlaps no other one, so only the bytes that it had are lost.
*/
static bool spoil_share_flat(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t *end = spoil_body(*b, SPOIL_SPACE, &len) + len / 4u;
    uint32_t *share = spoil_find_share(*b);
    uint32_t *next = share ? share + 6 : nullptr;
    uint32_t *last;

    (void)word;
    (void)more;
    while (next && next + 6 <= end && !next[0])
        next += 4;
    if (!share || share[0] != 1 || share[2] != share[4] || next + 6 > end
        || next[0] != 2 || next[1] != 1)
        return (false);
    last = next + 6 + (next[2] - next[4] + 7u) / 8u * 2u;
    if (where) {
        last[0] = share[4];
        last[1] = 0;
        return (true);
    }
    share[2] = share[4] = next[4];
    share[3] = share[5] = 0;
    return (true);
}

/* A system lists its last table 2 times, or a table after all of them. */
static bool spoil_system_list(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t high = spoil_list_tables(*b)->head[0];
    uint32_t *at = spoil_body(*b, SPOIL_SYSTEMS, &len);
    const uint32_t *end = at + len / 4u;

    (void)word;
    while (at < end && at[4] % 2u == 0)
        at += 6u + (at[4] + 1u) / 2u * 2u;
    if (at >= end || high > PAIRS)
        return (false);
    at[4]++;
    at[5 + at[4]] = where ? high : at[4 + at[4]] + more;
    return (true);
}

static bool spoil_system(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *at = spoil_body(*b, SPOIL_SYSTEMS, &len);

    at[word] = where ? where : change(at[word], more, 0);
    return (len != 0);
}

/* A word of the first system with no terms, which matches no table. */
static bool spoil_bare_system(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *at = spoil_body(*b, SPOIL_SYSTEMS, &len);
    const uint32_t *end = at + len / 4u;

    (void)where;
    while (at < end && (at[4] || at[5]))
        at += 6u + (at[4] + 1u) / 2u * 2u;
    if (at < end)
        at[word] = more;
    return (at < end);
}

/*
** The first system with no terms has a table in its list, and the lengths of the
** section and of the image are right.
*/
static bool spoil_bare_table(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *body = spoil_body(*b, SPOIL_SYSTEMS, &len);
    uint32_t *at = body;

    (void)where;
    while (at < body + len / 4u && (at[4] || at[5]))
        at += 6u + (at[4] + 1u) / 2u * 2u;
    if (at >= body + len / 4u)
        return (false);
    memmove(at + 8, at + 6, (size_t)(b->at + b->len - (uint8_t *)(at + 6)));
    at[word] = 1;
    at[6] = more;
    at[7] = 0;
    b->len += 8;
    len += 8;
    memcpy(body - 2, &len, 8);
    len = (uint64_t)b->len;
    memcpy(b->at + 24, &len, 8);
    return (true);
}

/* A word of the first change of an operation. */
static bool spoil_change(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint8_t *body = (uint8_t *)spoil_body(*b, SPOIL_CHANGES, &len);
    uint32_t *at = spoil_queued(body, len, where);

    if (!at || (more == NONE && at[word] % 8u == 1))
        return (false);
    at[word] = change(at[word], more, 0);
    return (true);
}

/* A list of numbers gets the room of the whole heap, and more. */
static bool spoil_resize(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint8_t *body = (uint8_t *)spoil_body(*b, SPOIL_CHANGES, &len);
    uint32_t *at = spoil_queued(body, len, RESIZE);

    if (at)
        at[word] = where / 4u + more;
    return (at != nullptr);
}

/* A message is attached to an entity. */
static bool spoil_send_attach(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint8_t *body = (uint8_t *)spoil_body(*b, SPOIL_CHANGES, &len);
    uint32_t *at = spoil_queued(body, len, where);

    if (!at)
        return (false);
    at[word] = ATTACH;
    at[0] = more;
    return (true);
}

/* A word of the first queue with as many marks. Its first mark is at 4. */
static bool spoil_queue_word(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint8_t *body = (uint8_t *)spoil_body(*b, SPOIL_CHANGES, &len);
    uint32_t *queue = spoil_queue(body, len, where);

    if (!queue)
        return (false);
    queue[word] = change(queue[word], more, 0);
    return (true);
}

/* 2 tables with the same counts: the rows of the first one come 2 times. */
static bool spoil_rows_twice(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_list_t *x = spoil_list_rows(*b);

    (void)word;
    (void)more;
    for (uint32_t i = 1; i < x->count; i++) {
        const uint32_t *old = x->at[i - 1u];

        if (x->at[i][1] == old[1] && x->at[i][2] == old[2]) {
            x->at[i][where] = old[where];
            return (true);
        }
    }
    return (false);
}

/* The first row of a sparse set has another generation of its entity. */
static bool spoil_row_old(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_list_t *x = spoil_list_tables(*b);
    spoil_kinds_t k;

    (void)where;
    spoil_read_kinds(*b, &k);
    for (uint32_t i = 0; i < x->count; i++) {
        const uint32_t *p = x->at[i];
        const uint64_t set = p[10] * (1ull << 32) + p[9];
        uint32_t *rows;

        if (!p[1] || !set || k.kept[__builtin_ctzll(set)] != BRIDGE_SPARSE_SET)
            continue;
        rows = spoil_find_rows(*b, i + 1u);
        if (!rows)
            return (false);
        rows[word] += more;
        return (true);
    }
    return (false);
}

/* The second row of a sparse set has the entity of the first one. */
static bool spoil_set_twice(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_list_t *x = spoil_list_tables(*b);
    spoil_kinds_t k;

    (void)where;
    (void)more;
    spoil_read_kinds(*b, &k);
    for (uint32_t i = 0; i < x->count; i++) {
        const uint32_t *p = x->at[i];
        const uint64_t set = p[10] * (1ull << 32) + p[9];
        uint32_t *rows = p[1] > 1 && set && k.kept[__builtin_ctzll(set)]
            == BRIDGE_SPARSE_SET ? spoil_find_rows(*b, i + 1u) : nullptr;

        if (!rows)
            continue;
        memcpy(rows + word + 2, rows + word, 8);
        return (true);
    }
    return (false);
}

/*
** A table that is gone comes after itself in the list of the free ones, or it
** has the first entity of a table, or the rows of the first one after it.
*/
static bool spoil_gone(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_list_t *x = spoil_list_tables(*b);
    const spoil_list_t *rows = spoil_list_rows(*b);
    uint64_t len;
    uint32_t *index = spoil_body(*b, 2, &len);
    uint32_t i = x->count;
    uint32_t e = 1;
    uint32_t k = 0;

    (void)more;
    while (i && x->at[i - 1u][0] & 1u)
        i--;
    while (k + 1u < rows->count && rows->at[k][0] < i)
        k++;
    while (e < index[0] && (!index[2 + 3ull * e]
        || index[2 + 3ull * e] == NONE))
        e++;
    if (!i || !rows->count || e == index[0])
        return (false);
    if (where == NEXT)
        x->at[i - 1u][word] = i;
    else if (where == ROWS)
        rows->at[k][word] = i;
    else
        index[2 + 3ull * e + word] = i;
    return (true);
}

/* The last table with rows has the first number after the tables. */
static bool spoil_rows_high(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_list_t *x = spoil_list_rows(*b);

    (void)where;
    if (x->count)
        x->at[x->count - 1][word] = spoil_list_tables(*b)->count + more;
    return (x->count != 0);
}

/* The last table that is gone is a live one in the list of the free ones. */
static bool spoil_gone_live(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_list_t *x = spoil_list_tables(*b);
    uint32_t *at = &x->head[where];
    uint32_t live = 0;

    (void)more;
    while (*at && x->at[*at - 1u][word])
        at = &x->at[*at - 1u][word];
    while (live < x->count && !(x->at[live][0] & 1u))
        live++;
    if (!*at || live == x->count)
        return (false);
    *at = live + 1u;
    return (true);
}

/* A system lists 1 of the tables, and not the other one. */
static bool is_told_apart(rules_bytes_t b, uint32_t t, uint32_t u)
{
    uint64_t len;
    const uint32_t *at = spoil_body(b, SPOIL_SYSTEMS, &len);
    const uint32_t *end = at + len / 4u;
    uint32_t n;

    while (at < end) {
        n = 0;
        for (uint32_t k = 0; k < at[4]; k++)
            n += (at[6 + k] == t) + (at[6 + k] == u);
        if (n == 1)
            return (true);
        at += 6u + (at[4] + 1u) / 2u * 2u;
    }
    return (false);
}

/*
** An empty table that is kept gets the set of another table with a name and as
** many types. No system tells the 2 apart, so only the names show it.
*/
static bool spoil_two_names(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_list_t *x = spoil_list_tables(*b);

    (void)more;
    for (uint32_t i = 0; i < x->count; i++)
        for (uint32_t k = 0; x->at[i][0] & 4u && k < x->count; k++) {
            uint32_t *p = x->at[i];
            const uint32_t *q = x->at[k];

            if (k == i || !(q[0] & where) || is_told_apart(*b, i + 1u, k + 1u)
                || __builtin_popcount(p[word]) + __builtin_popcount(p[word + 1])
                != __builtin_popcount(q[word]) + __builtin_popcount(q[word + 1]))
                continue;
            memcpy(p + word, q + word, 8);
            return (true);
        }
    return (false);
}

static const link_t LINKS[] = {
    { spoil_free_list, 0, 1, 0, "the free entities do not form one list" },
    { spoil_free_list, 1, 1, 0, "the free entities do not form one list" },
    { spoil_table_head, 1, 1, ZERO, "the free or kept tables do not form" },
    { spoil_table_head, 2, 3, ZERO, "the free or kept tables do not form" },
    { spoil_table_head, 0, 1, HIGH, "its tables are more than [budget]" },
    { spoil_table_head, 0, 2, HIGH, "its tables are more than [budget]" },
    { spoil_table_head, 0, 3, HIGH, "its tables are more than [budget]" },
    { spoil_table, GONE, 0, 2, "a table breaks a rule of the tables" },
    { spoil_table, GONE, 1, 1, "a table breaks a rule of the tables" },
    { spoil_table, GONE, 3, STEP, "a table breaks a rule of the tables" },
    { spoil_table, GONE, 7, HIGH, "a table breaks a rule of the tables" },
    { spoil_table, FULL, 7, 1, "a table breaks a rule of the tables" },
    { spoil_table, FULL, 2, ZERO, "a table breaks a rule of the tables" },
    { spoil_table, FULL, 4, 1, "a table breaks a rule of the tables" },
    { spoil_table, KEPT, 5, HIGH, "a table breaks a rule of the tables" },
    { spoil_table, KEPT, 6, HIGH, "a table breaks a rule of the tables" },
    { spoil_table, FULL, 1, NONE, "a table of the rows differs from its" },
    { spoil_rows_twice, 0, 0, 0, "a table of the rows differs from its" },
    { spoil_rows_high, 0, 0, 1, "a table of the rows differs from its" },
    { spoil_dead_bit, 0, 0, 1, "an entity of the index is not where" },
    { spoil_dead_bit, 1, 0, 1, "an entity of the index is not where" },
    { spoil_row_id, 4, 6, ZERO, "a row holds an id outside the entity" },
    { spoil_row_id, 4, 6, HIGH, "a row holds an id outside the entity" },
    { spoil_row_old, 0, 5, 1, "a row of a sparse set holds no live entity" },
    { spoil_at, 1, 2, 2, "a flag is neither 0 nor 1" },
    { spoil_at, 1, 3, 2, "a flag is neither 0 nor 1" },
    { spoil_at, 2, 1, HIGH, "its entity index is empty or longer than" },
    { spoil_at, SPOIL_REFS, 1, HIGH, "its references are more than" },
    { spoil_at, SPOIL_REFS, 2, MOST, "its references are more than" },
    { spoil_ref, 0, 0, MOST, "a reference points outside its pool" },
    { spoil_ref, 0, 2, MOST, "a reference points outside its pool" },
    { spoil_ref, 0, 3, MOST, "a reference points outside its pool" },
    { spoil_ref, 0, 6, HIGH, "a reference points outside its pool" },
    { spoil_ref, 1, 0, HIGH, "a list of references starts outside its" },
    { spoil_ref, 2, 0, HIGH, "a list of references starts outside its" },
    { spoil_ref_swap, 0, 4, 0, "the references do not form their lists" },
    { spoil_ref_swap, 1, 6, 0, "the references do not form their lists" },
    { spoil_ref_last, 0, 5, 0, "the references do not form their lists" },
    { spoil_ref_ring, 0, 4, 0, "the references do not form their lists" },
    { spoil_ref_ring, 1, 6, 0, "the references do not form their lists" },
    { spoil_set_twice, 0, 4, 0, "or two rows hold one entity" },
    { spoil_ref_join, 0, 4, 0, "the references do not form their lists" },
    { spoil_ref_join, 1, 6, 0, "the references do not form their lists" },
    { spoil_gone_live, 1, 7, 0, "the free or kept tables do not form" },
    { spoil_two_names, 2, 9, 0, "two tables hold one set, or a system" },
    { spoil_gone, NEXT, 7, 0, "the free or kept tables do not form" },
    { spoil_gone, ROWS, 0, 0, "a table of the rows differs from its" },
    { spoil_gone, ENTITY, 0, 0, "an entity of the index is not where" },
    { spoil_gap_pair, 0, 0, 0, "a gap of free space breaks the order" },
    { spoil_gap_pair, 0, 1, 0, "a gap of free space breaks the order" },
    { spoil_gap_pair, 2, 0, 0, "a gap of free space breaks the order" },
    { spoil_gap_pair, 2, 1, 0, "a gap of free space breaks the order" },
    { spoil_heap_word, 0, 0, 1, "its count of doomed blocks differs" },
    { spoil_heap_word, 1, 4, 1u << 20, "a block of the heap is outside" },
    { spoil_heap_word, 2, 0, 0, "a block of the heap is outside" },
    { spoil_arena_ranges, 2, 0, 1, "its shares of the arena count other" },
    { spoil_share_use, 0, 0, 8, "the use of a share is outside the share" },
    { spoil_share_flat, 0, 0, 0, "a share is outside the persistent arena" },
    { spoil_share_flat, 1, 0, 0, "a share is outside the persistent arena" },
    { spoil_share_use, 0, 0, 0, "the use of a share is outside the share" },
    { spoil_system, 0, 0, 4, "a system breaks a rule of the systems" },
    { spoil_system, 0, 3, 1u << 31, "a system breaks a rule of the systems" },
    { spoil_system, 0, 5, 1, "a system breaks a rule of the systems" },
    { spoil_bare_system, 0, 5, 2, "a system breaks a rule of the systems" },
    { spoil_bare_table, 0, 4, 1, "a system breaks a rule of the systems" },
    { spoil_system, 0, 4, 1u << 30, "a system matches more tables than" },
    { spoil_system, REFUSED_TABLES + 17, 4, 0, "a system matches a table" },
    { spoil_system_list, 0, 0, 0, "two tables hold one set, or a system" },
    { spoil_system_list, 1, 0, 0, "two tables hold one set, or a system" },
    { spoil_at, SPOIL_CHANGES, 0, 32, "a module breaks a rule of the" },
    { spoil_at, SPOIL_CHANGES, 6, 1u << 30, "a module breaks a rule of the" },
    { spoil_queue_word, 1, 0, 1u << 30, "a queue is longer than its room" },
    { spoil_queue_word, 1, 1, ZERO, "a queue is longer than its room" },
    { spoil_queue_word, 1, 4, 8, "a mark of a queue is out of its order" },
    { spoil_change, SEND, 0, 1, "a queued change breaks a rule of its op" },
    { spoil_change, SEND, 4, NONE, "a queued change breaks a rule of its op" },
    { spoil_send_attach, SEND, 5, 1, "a queued change breaks a rule of its" },
    { spoil_change, CLONE, 4, ZERO, "a queued change breaks a rule of its" },
    { spoil_change, RESIZE, 4, NONE, "a queued change breaks a rule of its" },
    { spoil_resize, HEAP, 7, 1, "a queued change holds a value outside" },
    { spoil_resize, HEAP, 7, 0, SPOIL_TAKEN },
    { spoil_at, 1, 2, FLIP | 1, SPOIL_TAKEN },
    { spoil_at, 1, 3, FLIP | 1, SPOIL_TAKEN },
    { spoil_at, 1, 4, 1, SPOIL_TAKEN },
    { spoil_at, SPOIL_CHANGES, 0, FLIP | 1, SPOIL_TAKEN },
    { spoil_at, SPOIL_CHANGES, 0, FLIP | 4, SPOIL_TAKEN },
    { spoil_at, SPOIL_CHANGES, 0, FLIP | 8, SPOIL_TAKEN },
    { spoil_at, SPOIL_CHANGES, 0, FLIP | 16, SPOIL_TAKEN },
    { spoil_at, SPOIL_CHANGES, 2, 1, SPOIL_TAKEN },
    { spoil_at, SPOIL_CHANGES, 4, 1, SPOIL_TAKEN },
    { spoil_system, 0, 0, FLIP | 1, SPOIL_TAKEN },
    { spoil_system, 0, 0, FLIP | 2, SPOIL_TAKEN },
    { spoil_system, 0, 1, 1, SPOIL_TAKEN },
    { spoil_system, 0, 2, 1, SPOIL_TAKEN },
    { spoil_dead_bit, 0, 1, 1, "an entity of the index is not where" },
};

/* A word of a section of a delta gets this value. */
static bool spoil_set_word(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *body = spoil_body(*b, where, &len);

    body[word] = more;
    return (len / 4u > word);
}

/* The index of a delta has some pages, and it states another form. */
static bool spoil_pages(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t *index = spoil_body(*b, where, &len);

    return (index[2] && !index[3] && spoil_set_word(b, where, word, more));
}

/* The references of a delta are in parts, of which the first is a run. */
static bool spoil_ref_run(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t *refs = spoil_body(*b, where, &len);

    return (refs[3] == 1 && refs[4] && spoil_set_word(b, where, word, more));
}

/* A module of a delta tells which ids stay, and its pad is not 0. */
static bool spoil_module_pad(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t *module = spoil_body(*b, where, &len);

    return (module[0] & 2u && spoil_set_word(b, where, word, more));
}

/*
** The second entry of the heap of a delta starts before the first one ends:
** the blocks between them come 2 times.
*/
static bool spoil_entry_back(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t *end = spoil_body(*b, SPOIL_SPACE, &len) + len / 4u;
    uint32_t *at = spoil_find_heap(*b) + 2;

    (void)where;
    if (at[0] != 1 || at[2] < 2)
        return (false);
    at += 4;
    at += 8u + (at[6] ? at[2] / 4u : 0);
    if (at + 8 > end || !at[word])
        return (false);
    at[word] = more;
    return (true);
}

/*
** The first entry of the heap of a delta is at the block before it, or it
** has another flag than 0 or 1.
*/
static bool spoil_entry_word(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint32_t *at = spoil_find_heap(*b) + 2;

    (void)where;
    if (at[0] != 1 || !at[2])
        return (false);
    at[4 + word] = more ? more : at[4];
    return (true);
}

/* The second table in the rows of a delta is the first one again. */
static bool spoil_table_again(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_list_t *x = spoil_list_rows(*b);

    (void)where;
    (void)word;
    if (x->count > 1)
        x->at[1][0] = x->at[0][0] + more;
    return (x->count > 1);
}

static const link_t DELTA_LINKS[] = {
    { spoil_set_word, SPOIL_CELLS, 0, 2, "the head of the cells of the" },
    { spoil_set_word, SPOIL_CELLS, 1, 1, "the head of the cells of the" },
    { spoil_pages, 2, 0, 1u << 30, "the delta holds more pages than its" },
    { spoil_pages, 2, 2, NONE, "the delta holds more pages than its" },
    { spoil_pages, 2, 3, 1, "the index of the delta is neither whole nor" },
    { spoil_pages, 2, 3, 2, "the index of the delta is neither whole nor" },
    { spoil_ref_run, SPOIL_REFS, 3, 2, "the references of the delta are" },
    { spoil_ref_run, SPOIL_REFS, 6, 0, "a run of references of the delta" },
    { spoil_ref_run, SPOIL_REFS, 6, NONE, "a run of references of the delta" },
    { spoil_ref_run, SPOIL_REFS, 7, NONE, "a run of references of the delta" },
    { spoil_module_pad, SPOIL_CHANGES, 9, 1, "a pad byte is not 0" },
    { spoil_entry_back, 2, 0, 0, "an entry of the heap of the delta is out" },
    { spoil_entry_word, 2, 1, 0, "an entry of the heap of the delta is out" },
    { spoil_entry_word, 2, 6, 2, "an entry of the heap of the delta is out" },
    { spoil_table_again, 4, 2, 0, "a table of the delta is out of its order" },
};

static const char *spoil_with(const link_t *x, rules_bytes_t *b)
{
    return (x->spoil(b, x->where, x->word, x->more) ? x->text : "");
}

const char *spoil_link(uint32_t i, rules_bytes_t *b)
{
    constexpr uint32_t OWN = sizeof(LINKS) / sizeof(*LINKS);

    if (i >= OWN)
        return (spoil_byte(i - OWN, b));
    return (spoil_with(&LINKS[i], b));
}

const char *spoil_delta_link(uint32_t i, rules_bytes_t *b)
{
    constexpr uint32_t OWN = sizeof(DELTA_LINKS) / sizeof(*DELTA_LINKS);

    if (i >= OWN)
        return (spoil_delta_byte(i - OWN, b));
    return (spoil_with(&DELTA_LINKS[i], b));
}
