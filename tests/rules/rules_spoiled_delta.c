/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_spoiled.h"

/*
** Wrong facts of a delta. Its words from 0 are those of the header: the tick
** at 4, the tick that it starts from at 10, and a pad at 11.
*/
constexpr uint32_t STEP = 16;

typedef struct {
    rules_bytes_t *b;
    rules_bytes_t base;
    spoil_kinds_t k;
} forged_t;

static uint32_t *words_of(const forged_t *f)
{
    return ((uint32_t *)(void *)f->b->at);
}

static bool forge_pad(forged_t *f)
{
    words_of(f)[11] = 1;
    return (true);
}

static bool forge_tick(forged_t *f)
{
    words_of(f)[4] = words_of(f)[10];
    return (true);
}

static bool forge_start(forged_t *f)
{
    words_of(f)[10]--;
    return (true);
}

/* The run after this one. A run has 1 byte for each bit. */
uint32_t *spoil_next_run(uint32_t *run, uint32_t size, bool bits)
{
    const uint64_t count = run[1];

    return (run + 2 + (bits ? (count + 7u) / 8u * 2u : 0)
        + (size * count + 7u) / 8u * 2u);
}

void spoil_read_runs(rules_read_t *r, uint32_t runs, uint32_t size, bool bits)
{
    uint32_t v[2];

    while (runs-- && rules_read_words(r, v)) {
        (void)rules_read(r, bits ? v[1] : 0);
        (void)rules_read(r, (uint64_t)size * v[1]);
    }
}

void spoil_read_rows(rules_read_t *r, const spoil_kinds_t *k,
    spoil_rows_t *x)
{
    uint32_t *at = rules_read(r, 16);
    uint32_t v[2] = {};

    *x = (spoil_rows_t){ .at = at, .who = (uint32_t *)(void *)r->at };
    if (at && at[3] && rules_read_words(r, v))
        spoil_read_runs(r, v[0], 8, false);
    else if (at)
        (void)rules_read(r, 8ull * at[1]);
    for (uint32_t i = 0; !r->past && i < at[2]; i++) {
        uint32_t *column = (uint32_t *)(void *)r->at;
        const uint32_t id = rules_read_words(r, v) ? v[0] % SPOIL_IDS : 0;
        const bool bits = k->kept[id] == BRIDGE_TOGGLE;

        x->column[id] = column;
        if (at[3]) {
            spoil_read_runs(r, v[1], k->size[id], bits);
            continue;
        }
        (void)rules_read(r, bits ? (at[1] + 63ull) / 64u * 8u : 0);
        (void)rules_read(r, (uint64_t)k->size[id] * at[1]);
    }
}

const spoil_list_t *spoil_list_rows(rules_bytes_t b)
{
    static spoil_kinds_t kinds;
    static spoil_list_t x;
    spoil_rows_t one;
    rules_read_t r = rules_open_section(b, 4);
    uint32_t n[2];

    x.count = 0;
    x.head = (uint32_t *)(void *)r.at;
    spoil_read_kinds(b, &kinds);
    (void)rules_read_words(&r, n);
    while (!r.past && x.count < n[0] && x.count < SPOIL_SPOTS) {
        spoil_read_rows(&r, &kinds, &one);
        x.at[x.count] = one.at;
        x.count += !r.past;
    }
    return (&x);
}

uint32_t *spoil_find_rows(rules_bytes_t b, uint32_t table)
{
    const spoil_list_t *x = spoil_list_rows(b);

    for (uint32_t i = 0; i < x->count; i++)
        if (x->at[i][0] == table)
            return (x->at[i]);
    return (nullptr);
}

/* A part names the table before its own one, which neither of the 2 lists. */
static bool forge_table(forged_t *f)
{
    const spoil_list_t *x = spoil_list_rows(*f->b);
    uint32_t last = 0;
    uint32_t *at;

    for (uint32_t i = 0; i < x->count; i++) {
        at = x->at[i];
        if (at[3] && at[0] > last + 1u && !spoil_find_rows(f->base,
            at[0] - 1u)) {
            at[0]--;
            return (true);
        }
        x = spoil_list_rows(*f->b);
        last = at[0];
    }
    return (false);
}

/* The last part, and each table after it, has a number past all others. */
static bool forge_table_past(forged_t *f)
{
    const spoil_list_t *x = spoil_list_rows(*f->b);
    uint32_t last = x->count;

    while (last && !x->at[last - 1u][3])
        last--;
    for (uint32_t i = last; last && i <= x->count; i++)
        x->at[i - 1u][0] += REFUSED_TABLES;
    return (last != 0);
}

/*
** The first table of the rows has the number 0, which no table has, and a count
** of columns that no walk ends.
*/
static bool forge_table_order(forged_t *f)
{
    uint64_t len;
    uint32_t *at = spoil_body(*f->b, 4, &len);

    at[2] = 0;
    at[4] = UINT32_MAX;
    at[5] = 0;
    return (at[0] != 0);
}

/* The first table of the rows is neither whole nor a part. */
static bool forge_table_flag(forged_t *f)
{
    uint64_t len;
    uint32_t *at = spoil_body(*f->b, 4, &len);

    at[5] = 2;
    return (at[0] != 0);
}

/* The runs of the first column of a part that has more than 1 run, or none. */
static uint32_t *find_runs(const forged_t *f, uint32_t *rows)
{
    const spoil_list_t *x = spoil_list_rows(*f->b);

    for (uint32_t i = 0; i < x->count; i++) {
        const uint32_t *at = x->at[i];
        uint32_t *c = x->at[i] + 6;

        for (uint32_t k = 0; at[3] && k < at[4]; k++)
            c = spoil_next_run(c, 8, false);
        *rows = at[1];
        if (at[3] && at[2] && c[1] > 1)
            return (c);
    }
    return (nullptr);
}

/* A run of a column goes 1 row past those of its table. */
static bool forge_run_past(forged_t *f)
{
    uint32_t rows;
    uint32_t *c = find_runs(f, &rows);

    if (c)
        c[2] = rows - c[3] + 1;
    return (c != nullptr);
}

/* The second run of a column begins on the last row of the first one. */
static bool forge_run_order(forged_t *f)
{
    uint32_t rows;
    uint32_t *c = find_runs(f, &rows);
    const uint32_t size = c ? f->k.size[c[0] % SPOIL_IDS] : 0;
    const bool toggle = c && f->k.kept[c[0] % SPOIL_IDS] == BRIDGE_TOGGLE;

    if (c)
        spoil_next_run(c + 2, size, toggle)[0] = c[2] + c[3] - 1;
    return (c != nullptr);
}

/* A run of a column has no row. */
static bool forge_run_none(forged_t *f)
{
    uint32_t rows;
    uint32_t *c = find_runs(f, &rows);

    if (c)
        c[3] = 0;
    return (c != nullptr);
}

/* The first parts have as many rows as the index has entities. */
static bool raise_parts(forged_t *f, uint32_t most)
{
    uint64_t len;
    const uint32_t high = spoil_body(*f->b, 2, &len)[0];
    const spoil_list_t *x = spoil_list_rows(*f->b);
    uint32_t parts = 0;

    for (uint32_t i = 0; i < x->count; i++)
        if (x->at[i][3] && parts++ < most)
            x->at[i][1] = high;
    return (parts != 0);
}

static bool forge_rows(forged_t *f)
{
    return (raise_parts(f, 8));
}

/*
** The index is whole and has all the entities of [budget] entities, and each
** part of a table has as many rows. All the counts agree, but the columns
** have no room for so many bytes.
*/
static bool forge_most(forged_t *f)
{
    constexpr uint32_t HIGH = REFUSED_ENTITIES;
    constexpr uint64_t WANT = 16u + 12ull * HIGH + 16ull * (HIGH / 64u);
    uint64_t len;
    uint32_t *at = spoil_body(*f->b, 2, &len);
    const uint8_t *end = (const uint8_t *)at + (len + 7u) / 8u * 8u;
    const uint64_t rest = (uint64_t)(f->b->at + f->b->len - end);
    const uint64_t head = (uint64_t)((uint8_t *)at - f->b->at);
    rules_bytes_t more = { calloc(1, (size_t)(head + WANT + rest)),
        (int64_t)(head + WANT + rest) };

    if (!more.at)
        return (false);
    memcpy(more.at, f->b->at, (size_t)head);
    memcpy(more.at + head, (uint32_t[4]){ HIGH, 0, 0, 1 }, 16);
    memcpy(more.at + head - 8, &WANT, 8);
    memcpy(more.at + head + WANT, end, (size_t)rest);
    memcpy(more.at + 24, &more.len, 8);
    free(f->b->at);
    *f->b = more;
    return (raise_parts(f, UINT32_MAX));
}

/* The place of the flag of the heap, which says if it is in parts. */
static uint32_t *find_flag(const forged_t *f)
{
    return (spoil_find_heap(*f->b) + 2);
}

static bool forge_flag(forged_t *f)
{
    *find_flag(f) = 2;
    return (true);
}

/* The heap says that it is whole, and states more blocks than it has. */
static bool forge_blocks(forged_t *f)
{
    uint32_t *flag = find_flag(f);

    flag[0] = 0;
    flag[-2] += 1u << 20;
    return (true);
}

/* The heap says that it is whole, and the section ends before its block. */
static bool forge_no_block(forged_t *f)
{
    uint64_t len;
    uint32_t *at = spoil_body(*f->b, SPOIL_SPACE, &len);
    uint32_t *flag = find_flag(f);

    flag[0] = 0;
    flag[-2] = 1;
    spoil_end(f->b, at, len, (uint64_t)(flag + 2 - at));
    return (true);
}

/* The heap of the image has a block of another length at this place. */
static bool has_other(const forged_t *f, uint32_t place, uint32_t bytes)
{
    const spoil_heap_t h = spoil_heap(f->base);
    const uint32_t *block = h.block;

    for (uint32_t i = 0; i < h.count; i++) {
        if (block[0] == place)
            return (block[1] != bytes);
        block += 6u + block[1] / 4u;
    }
    return (false);
}

/* A block that the image holds gets another length, and no bytes. */
static bool forge_block(forged_t *f)
{
    uint32_t *flag = find_flag(f);
    uint32_t *at = flag + 4;

    for (uint32_t i = 0; flag[0] == 1 && i < flag[2]; i++) {
        if (at[1] != UINT32_MAX && has_other(f, at[1], at[2] + STEP)) {
            at[2] += STEP;
            at[6] = 0;
            return (true);
        }
        at += 8u + (at[6] ? at[2] / 4u : 0u);
    }
    return (false);
}

/* The pad of an entry of the heap is not 0. */
static bool forge_entry_pad(forged_t *f)
{
    uint32_t *flag = find_flag(f);
    uint32_t *at = flag + 4;

    if (flag[0] != 1 || !flag[2])
        return (false);
    at[7] = 1;
    return (true);
}

/* A length of a block that is no whole count of steps. */
static bool forge_step(forged_t *f)
{
    uint32_t *flag = find_flag(f);

    if (flag[0] != 1 || !flag[2] || flag[4 + 1] == UINT32_MAX)
        return (false);
    flag[4 + 2] += 1;
    return (true);
}

/* A section after the modules has the number of the next one. */
static bool forge_section(forged_t *f)
{
    uint64_t len;

    (spoil_body(*f->b, SPOIL_CELLS, &len) - 4)[0]++;
    return (true);
}

/*
** The head of a module that gives its new ids only has the count of all of
** them, and then of the new ones. It keeps 1 more than the image has.
*/
static bool forge_kept(forged_t *f)
{
    uint64_t len;
    uint32_t *at = spoil_body(*f->b, SPOIL_CHANGES, &len);
    const uint32_t *had = spoil_body(f->base, SPOIL_CHANGES, &len);

    if (!(at[0] & 2u))
        return (false);
    at[6] = had[6] + at[8] + 1u;
    return (true);
}

/* The first share of a delta that gives its shares in parts, or null. */
static uint32_t *find_share(const forged_t *f)
{
    uint32_t *flag = find_flag(f);
    uint32_t *at = flag + 4;

    for (uint32_t i = 0; flag[0] == 1 && i < flag[2]; i++)
        at += 8u + (at[6] ? at[2] / 4u : 0u);
    return (flag[0] == 1 && at[0] == 1 ? at + 2 : nullptr);
}

/*
** The first run of the shares. A share has 4 words, each range of it 4, of
** which the third counts its runs, and each run 2 and its bytes.
*/
static uint32_t *find_share_run(const forged_t *f)
{
    const uint32_t *end = (const uint32_t *)(const void *)(f->b->at
        + f->b->len);
    uint32_t *at = find_share(f);

    while (at && at + 8 < end) {
        const uint32_t ranges = at[0];

        at += 4;
        for (uint32_t i = 0; i < ranges; i++, at += 4)
            if (at[2])
                return (at + 4);
    }
    return (nullptr);
}

static bool forge_share_none(forged_t *f)
{
    uint32_t *run = find_share_run(f);

    if (run)
        run[1] = 0;
    return (run != nullptr);
}

static bool forge_share_past(forged_t *f)
{
    uint32_t *run = find_share_run(f);

    if (run)
        run[0] = 1u << 20;
    return (run != nullptr);
}

/* The bytes of a run of a range are to the end of its chunk, or of its use. */
static uint32_t *pass_share_runs(uint32_t *at, uint32_t runs, uint32_t use)
{
    uint64_t end;

    for (; runs; runs--) {
        end = 64ull * ((uint64_t)at[0] + at[1]);
        end = end < use ? end : use;
        at += 2 + (end - 64ull * at[0]) / 4u;
    }
    return (at);
}

/* A range gets 1 more run, at its end or at the end of its use. */
static bool add_share_run(forged_t *f, uint32_t *range, uint32_t use)
{
    uint64_t len;
    uint32_t *body = spoil_body(*f->b, SPOIL_SPACE, &len);
    uint32_t *at = pass_share_runs(range + 4, range[2], use);
    const uint64_t rest = len - (uint64_t)((uint8_t *)at - (uint8_t *)body);

    spoil_end(f->b, body, len, len / 4u + 2);
    memmove(at + 2, at, (size_t)rest);
    at[0] = use / 64u;
    at[1] = 1;
    range[2]++;
    return (true);
}

/* A range that is used to the end of a chunk has a run that starts there. */
static bool forge_share_end(forged_t *f)
{
    uint64_t len;
    const uint32_t *end = spoil_body(*f->b, SPOIL_SPACE, &len) + len / 4u;
    uint32_t *at = find_share(f);

    while (at && at + 4 < end) {
        const uint32_t *head = at;

        at += 4;
        for (uint32_t i = 0; i < head[0]; i++) {
            const uint32_t use = i + 1 < head[1] ? at[1] : i + 1 == head[1]
                ? head[2] - at[0] : 0;

            if (use && use % 64u == 0)
                return (add_share_run(f, at, use));
            at = pass_share_runs(at + 4, at[2], use);
        }
    }
    return (false);
}

/*
** The cells of the first direct-indexed type: 1, and the count of their runs.
** No type before it has a singleton or a list, so each has 2 words.
*/
static uint32_t *find_cells(const forged_t *f)
{
    uint64_t len;
    uint32_t *at = spoil_body(*f->b, SPOIL_CELLS, &len);
    uint32_t id = 0;

    if (at[0] != 1)
        return (nullptr);
    at += 2;
    while (id < SPOIL_IDS && f->k.kept[id] != BRIDGE_DIRECT_INDEXED) {
        if (at[1] || f->k.kept[id] == BRIDGE_SINGLETON)
            return (nullptr);
        at += f->k.kept[id] ? 2 : 0;
        id++;
    }
    return (id < SPOIL_IDS && f->k.size[id] == 4 && at[3] ? at + 2 : nullptr);
}

/*
** The new holders of a type have no value, and the delta leaves them out. They
** have none in the image before it, so the join is the same.
*/
static bool forge_cells_less(forged_t *f)
{
    uint64_t len;
    const uint32_t was = spoil_body(f->base, 2, &len)[0];
    uint32_t *body = spoil_body(*f->b, SPOIL_CELLS, &len);
    uint32_t *cells = find_cells(f);
    uint32_t *run = cells + 2;
    uint32_t *next;
    uint32_t keep;

    for (uint32_t i = 1; cells && i < cells[1]; i++)
        run = spoil_next_run(run, 4, true);
    if (!cells || run[0] + run[1] <= was)
        return (false);
    next = spoil_next_run(run, 4, true);
    keep = run[0] < was ? was - run[0] : 0;
    for (uint32_t i = keep; i < run[1]; i++)
        if (((uint8_t *)(run + 2))[i] || run[2 + (run[1] + 7u) / 8u * 2u + i])
            return (false);
    memmove(run + 2 + (keep + 7u) / 8u * 2u, run + 2 + (run[1] + 7u) / 8u * 2u,
        (keep + 1u) / 2u * 8u);
    run[1] = keep;
    cells[1] -= !keep;
    run = keep ? spoil_next_run(run, 4, true) : run;
    memmove(run, next, (size_t)(len - 4u * (uint64_t)(next - body)));
    spoil_end(f->b, body, len, len / 4u - (uint64_t)(next - run));
    return (true);
}

/* The shares are in parts, and 1 more comes after those of the image. */
static bool forge_share_more(forged_t *f)
{
    uint64_t len;
    uint32_t *at = spoil_body(*f->b, SPOIL_SPACE, &len);

    if (!find_share(f))
        return (false);
    spoil_end(f->b, at, len, len / 4u + 4);
    memset(at + len / 4u, 0, 16);
    return (true);
}

static const struct {
    bool (*forge)(forged_t *f);
    const char *text;
} FACTS[] = {
    { forge_pad, "a pad byte is not 0" },
    { forge_tick, "the delta was not taken after the tick that it" },
    { forge_start, "the world did not apply the image that the delta" },
    { forge_table, "a part of the delta differs from the table of its" },
    { forge_table_past, "a part of the delta differs from the table of its" },
    { forge_table_order, "a table of the delta is out of its order" },
    { forge_table_flag, "a table of the delta is neither whole nor a part" },
    { forge_run_past, "a run of the delta is out of its order or past the" },
    { forge_run_order, "a run of the delta is out of its order or past the" },
    { forge_run_none, "a run of the delta is out of its order or past the" },
    { forge_rows, "the join differs from the state that the delta states" },
    { forge_most, "the tables of the delta are more than [budget] columns" },
    { forge_blocks, "it ends inside the section" },
    { forge_no_block, "it ends inside the section" },
    { forge_flag, "the head of the heap of the delta is not 0 or 1" },
    { forge_entry_pad, "an entry of the heap of the delta is out of its order" },
    { forge_step, "an entry of the heap of the delta is out of its order" },
    { forge_section, "a section is out of its order" },
    { forge_block, "an entry of the heap of the delta holds no bytes" },
    { forge_share_none, "a run of a share of the delta is empty" },
    { forge_share_past, "a run of a share of the delta is empty" },
    { forge_share_more, "a share of the delta differs from its image" },
    { forge_share_end, "a run of a share of the delta is empty" },
    { forge_cells_less, SPOIL_TAKEN },
    { forge_kept, "a module of the delta keeps ids that its image does not" },
};

const char *spoil_delta_fact(uint32_t i, const rules_bytes_t *b,
    rules_bytes_t *bad)
{
    constexpr uint32_t OWN = sizeof(FACTS) / sizeof(*FACTS);
    static forged_t f;

    *bad = (rules_bytes_t){ calloc(1, (size_t)b[1].len + 64u), b[1].len };
    if (!bad->at)
        return (nullptr);
    memcpy(bad->at, b[1].at, (size_t)b[1].len);
    if (i >= OWN)
        return (spoil_delta_link(i - OWN, bad));
    f = (forged_t){ .b = bad, .base = b[0] };
    spoil_read_kinds(*bad, &f.k);
    return (FACTS[i].forge(&f) ? FACTS[i].text : "");
}
