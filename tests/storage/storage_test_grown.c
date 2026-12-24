/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage_room.h"
#include "storage_test.h"

/*
** The rule of what grows with a count, over random numbers:
** - A table that needs room takes table_growth percent of its room, or the
**   rows that come if these are more or if the larger block does not fit. A
**   table with room for its rows never moves.
** - A matrix has n rows of n bits, all 0, or none if there is no memory.
** - The levels of a group are the longest chains of its pairs, found in at
**   most n rounds, and in 2 if the list has the systems in their order.
*/
constexpr uint32_t GROWN_SEEDS = 64;
constexpr uint32_t GROWN_FRAMES = 24;
constexpr uint32_t GROWN_BATCH = 256;
constexpr uint32_t GROWN_GROUP = 48;
constexpr uint64_t GROWN_ROW = 16;
constexpr uint64_t GROWN_SURE = 8 << 20;
constexpr uint64_t GROWN_NEVER = 64 << 20;
constexpr char GROWN_ME[] = "st:store@0.1.0";

typedef struct {
    uint64_t state;
    uint64_t inputs;
    uint64_t seed;
    const char *wrong;
} grown_t;

static uint32_t draw(grown_t *g, uint32_t most)
{
    g->state ^= g->state << 13;
    g->state ^= g->state >> 7;
    g->state ^= g->state << 17;
    return ((uint32_t)(g->state % most));
}

/* The digest holds the counts and the edges that the code takes. */
static void note(grown_t *g, uint64_t x)
{
    g->inputs = (g->inputs ^ x) * 0x100000001b3ull;
}

static bool fail(const grown_t *g, const char *what, uint64_t is,
    uint64_t must)
{
    printf("grown: seed %llu: FAIL: %s is %llu, and not %llu\n",
        (unsigned long long)g->seed, what, (unsigned long long)is,
        (unsigned long long)must);
    return (false);
}

/* A percent from 100, near a small one, or so large that it never fits. */
static uint32_t draw_growth(grown_t *g)
{
    const uint32_t kind = draw(g, 4);

    if (kind == 0)
        return (100 + draw(g, 2));
    if (kind == 3)
        return (UINT32_MAX - draw(g, 3));
    return (100 + draw(g, 400));
}

/* The host gives the type of the module to count new entities. */
static bool put_rows(storage_test_t *t, uint32_t count)
{
    static const float VALUE[2] = { 1, 2 };
    uint64_t ids[GROWN_BATCH];
    bridge_edit_t e[GROWN_BATCH];

    if (bridge_spawn(t->w, GROWN_ME, ids, count))
        return (false);
    for (uint32_t i = 0; i < count; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, 0, ids[i], VALUE };
    return (!bridge_write(t->w, GROWN_ME, e, count));
}

static bool judge_table(const grown_t *g, const storage_test_t *t,
    uint32_t *room, uint32_t rows)
{
    const table_t *tab = &t->w->storage->tables[1];
    const uint64_t longer = (uint64_t)*room * t->cfg.table_growth / 100;
    const uint64_t asks = longer < UINT32_MAX ? longer : UINT32_MAX;
    uint32_t must = *room;

    if (tab->rows != rows)
        return (fail(g, "the count of rows", tab->rows, rows));
    if (rows > *room)
        must = rows > asks || asks * GROWN_ROW > GROWN_NEVER ? rows
            : (uint32_t)asks;
    if (rows > *room && asks > rows && asks * GROWN_ROW > GROWN_SURE
        && tab->room == rows)
        must = rows;
    must += g->wrong && !strcmp(g->wrong, "room");
    if (tab->room != must)
        return (fail(g, "the room of the table", tab->room, must));
    *room = tab->room;
    return (true);
}

static bool grow_tables(grown_t *g, storage_test_t *t)
{
    bridge_artifact_t a = storage_test_state(ONE_MORE_PATH, 4096, 4096,
        1 << 16);
    uint32_t room = 0;
    uint32_t rows = 0;
    bool ok = true;

    t->cfg.table_growth = draw_growth(g);
    note(g, t->cfg.table_growth);
    if (t->w)
        (void)bridge_destroy(t->w);
    t->w = bridge_create(&t->cfg, storage_test_hear, t);
    a.cfg.identity = GROWN_ME;
    if (!t->w || bridge_load(t->w, &a))
        return (fail(g, "the load", 1, 0));
    for (uint32_t i = 0; ok && i < GROWN_FRAMES; i++) {
        const uint32_t count = draw(g, 3) ? 1 + draw(g, 8)
            : 1 + draw(g, GROWN_BATCH);

        rows += count;
        note(g, count);
        ok = put_rows(t, count) ? judge_table(g, t, &room, rows)
            : fail(g, "a write", 1, 0);
    }
    return (ok);
}

/* A small matrix takes each bit, and one past all memory is none. */
static bool make_matrix(grown_t *g)
{
    const uint32_t small = draw(g, 200);
    const uint32_t n = draw(g, 2) ? small : UINT32_MAX - draw(g, 1 << 20);
    schedule_matrix_t m = {};
    const bool made = schedule_init_matrix(&m, n);
    uint64_t bits = 0;

    note(g, n);
    if (made != (n == small) || m.words != (n + 63ull) / 64) {
        free(m.bits);
        return (fail(g, "the matrix", m.words, (n + 63ull) / 64));
    }
    for (uint32_t i = 0; made && i < n * m.words; i++)
        bits += m.bits[i] != 0;
    for (uint32_t i = 0; made && i < n; i++)
        schedule_add_edge(&m, i, n - 1);
    for (uint32_t i = 0; made && i < n; i++)
        bits += !schedule_reaches(&m, i, n - 1);
    free(m.bits);
    return (!bits || fail(g, "the count of wrong bits", bits, 0));
}

/*
** A group of n systems, where i comes before some of the later ones. Place
** i of the list holds system at[i]. The level of a system is the length of
** the longest chain before it.
*/
static bool count_group(grown_t *g, bridge_system_t *all, uint32_t n,
    bool sorted)
{
    bridge_system_t *in[GROWN_GROUP];
    uint32_t at[GROWN_GROUP];
    uint32_t level[GROWN_GROUP] = {};
    schedule_phase_t p = { .in = in, .n = n };
    uint64_t tests;
    bool ok = schedule_init_matrix(&p.reach, n);

    for (uint32_t i = 0; i < n; i++) {
        const uint32_t to = sorted ? i : draw(g, i + 1);

        at[i] = at[to];
        at[to] = i;
        in[i] = &all[i];
    }
    for (uint32_t i = n; ok && i-- > 0;)
        for (uint32_t j = i + 1; j < n; j++)
            if (!draw(g, 4)) {
                note(g, 64ull * at[i] + at[j]);
                schedule_add_edge(&p.reach, at[i], at[j]);
            }
    for (uint32_t j = 0; ok && j < n; j++)
        for (uint32_t i = 0; i < j; i++)
            if (schedule_reaches(&p.reach, at[i], at[j])
                && level[j] <= level[i])
                level[j] = level[i] + 1;
    tests = ok ? storage_test_level(&p) : 0;
    for (uint32_t i = 0; ok && i < n; i++)
        ok = in[at[i]]->level == level[i] || fail(g, "a level",
            in[at[i]]->level, level[i]);
    free(p.reach.bits);
    return (ok && (tests <= (uint64_t)(sorted ? 2 : n + 1) * n * n
        || fail(g, "the count of the tests of a pair", tests, 2ull * n * n)));
}

static bool count_levels(grown_t *g)
{
    const uint32_t n = 1 + draw(g, GROWN_GROUP);
    bridge_system_t *all = calloc(n, sizeof(*all));
    const bool ok = all && count_group(g, all, n, true)
        && count_group(g, all, n, false);

    free(all);
    return (ok);
}

/* grown <count of seeds>, or <count>:room, where the model is wrong. */
enum storage_test_end storage_test_grow(storage_test_t *t)
{
    static uint64_t inputs[GROWN_SEEDS];
    char *end = nullptr;
    const uint32_t seeds = t->more ? (uint32_t)strtoul(t->more, &end, 10) : 8;
    uint32_t failed = 0;

    for (uint32_t i = 0; i < seeds; i++) {
        grown_t g = { .seed = i + 1, .inputs = 0xcbf29ce484222325ull,
            .state = (i + 1)
            * 0x9e3779b97f4a7c15ull, .wrong = end && *end == ':' ? end + 1
            : nullptr };
        bool ok = grow_tables(&g, t);

        for (uint32_t k = 0; ok && k < 16; k++)
            ok = make_matrix(&g) && count_levels(&g);
        failed += !ok;
        inputs[i % GROWN_SEEDS] = g.inputs;
    }
    printf("inputs:");
    for (uint32_t i = 0; i < seeds && i < GROWN_SEEDS; i++)
        printf(" %016llx", (unsigned long long)inputs[i]);
    printf("\ngrown: seeds 1 to %u: %u passed, %u failed\n", seeds,
        seeds - failed, failed);
    return (STORAGE_TEST_DONE);
}
