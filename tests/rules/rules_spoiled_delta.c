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

/* Passes the runs of a column, or of the ids of the rows. */
static uint32_t *pass_runs(uint32_t *at, uint32_t runs, uint32_t size,
    bool toggle)
{
    uint32_t count;

    for (uint32_t i = 0; i < runs; i++) {
        count = at[1];
        at += 2;
        if (toggle)
            at += (count + 7u) / 8u * 2u;
        at += (uint32_t)(((uint64_t)size * count + 7u) / 8u * 2u);
    }
    return (at);
}

/* Passes 1 table of the rows, which is whole or a part. */
static uint32_t *pass_table(const forged_t *f, uint32_t *at)
{
    const uint32_t rows = at[1];
    const uint32_t count = at[2];
    const bool part = at[3];

    at = part ? pass_runs(at + 6, at[4], 8, false) : at + 4 + 2ull * rows;
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t size = f->k.size[at[0] % SPOIL_IDS];
        const bool toggle = f->k.kept[at[0] % SPOIL_IDS] == BRIDGE_TOGGLE;

        if (part) {
            at = pass_runs(at + 2, at[1], size, toggle);
            continue;
        }
        at += 2u + (toggle ? (rows + 63u) / 64u * 2u : 0u);
        at += ((uint64_t)size * rows + 7u) / 8u * 2u;
    }
    return (at);
}

/* A part names the table before its own one, which the image does not list. */
static bool forge_table(forged_t *f)
{
    uint64_t len;
    uint32_t *at = spoil_body(*f->b, 4, &len);
    const uint32_t count = at[0];
    uint32_t last = 0;

    at += 2;
    for (uint32_t i = 0; i < count; i++) {
        if (at[3] && at[0] > last + 1u) {
            at[0]--;
            return (true);
        }
        last = at[0];
        at = pass_table(f, at);
    }
    return (false);
}

/* The last part, and each table after it, has a number past all others. */
static bool forge_table_past(forged_t *f)
{
    uint64_t len;
    uint32_t *at = spoil_body(*f->b, 4, &len);
    const uint32_t count = at[0];
    uint32_t last = count;

    at += 2;
    for (uint32_t i = 0; i < count; i++, at = pass_table(f, at))
        last = at[3] ? i : last;
    at = spoil_body(*f->b, 4, &len) + 2;
    for (uint32_t i = 0; i < count; i++, at = pass_table(f, at))
        at[0] += i >= last ? REFUSED_TABLES : 0;
    return (last < count);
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
    uint64_t len;
    uint32_t *at = spoil_body(*f->b, 4, &len);
    const uint32_t count = at[0];
    uint32_t *c;

    at += 2;
    for (uint32_t i = 0; i < count; i++) {
        c = at[3] ? pass_runs(at + 6, at[4], 8, false) : at;
        *rows = at[1];
        if (at[3] && at[2] && c[1] > 1)
            return (c);
        at = pass_table(f, at);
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
        pass_runs(c + 2, 1, size, toggle)[0] = c[2] + c[3] - 1;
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
    uint32_t *at = spoil_body(*f->b, 4, &len);
    const uint32_t count = at[0];
    uint32_t *next;
    uint32_t parts = 0;

    at += 2;
    for (uint32_t i = 0; i < count; i++) {
        next = pass_table(f, at);
        if (at[3] && parts++ < most)
            at[1] = high;
        at = next;
    }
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
    uint64_t len;
    uint32_t *at = spoil_body(*f->b, SPOIL_SPACE, &len);

    at = spoil_region(&at, 2);
    return (at + 4 + 2ull * at[0]);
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
