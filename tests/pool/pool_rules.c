/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pool_rules.h"
#include "sweep.h"

/*
** Model rule of the pool: a seed draws the workers, a batch, the jobs of the
** caller, and a meeting of jobs that wait for each other, as many as the
** threads at most. Each job runs 1 time in each round, and the run returns
** after the last end. The jobs of the caller run on it, in the order of the
** batch and before it takes another one. With no worker or 1 job, all do.
** Then a call of the create is refused: it gives a pool only if the create
** makes fewer calls. A run wakes a worker for each other job at most, and a
** worker with no job sleeps. The words twice, free, short, refused and awake
** each break the play or the model. A run with no word also tries each, and
** counts those that a seed refutes.
*/

typedef struct {
    uint64_t state;
    uint64_t inputs;
} rng_t;

static const char *const WORDS[WRONGS] = { "", "twice", "free", "short",
    "refused", "awake" };

constexpr uint64_t SEEDS = 64;

static uint32_t reached[5];
static uint64_t inputs[SEEDS];

static uint32_t below(rng_t *g, uint32_t n)
{
    uint64_t x = 0;

    g->state += 0x9e3779b97f4a7c15ull;
    x = g->state;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
    x = (x ^ (x >> 31)) % n;
    return ((uint32_t)x);
}

/*
** Picks the jobs of the meeting, with 1 job of the caller at most. A batch
** that lacks a job has no meeting, since the others would wait for it.
*/
static void draw_meeting(pool_play_t *y, rng_t *g)
{
    const uint32_t threads = y->workers + 1 + (y->wrong == WRONG_SHORT);
    uint32_t want = threads < y->count ? threads : y->count;
    bool caller = false;

    if (y->wrong != WRONG_SHORT)
        want = 1 + below(g, want);
    if (y->wrong == WRONG_TWICE)
        want = 1;
    for (uint32_t i = 0; i < y->count && y->meeting < want; i++) {
        if (y->jobs[i].pinned && caller)
            continue;
        caller = caller || y->jobs[i].pinned;
        y->jobs[i].meets = true;
        y->meeting++;
    }
}

static void draw(pool_play_t *y, rng_t *g)
{
    static const uint32_t PINNED[4] = { 0, 1, 2, 4 };
    const uint32_t pinned = PINNED[below(g, 4)];

    y->workers = below(g, RULES_WORKERS);
    y->count = below(g, 3) ? below(g, RULES_JOBS + 1)
        : below(g, y->workers + 2);
    y->rounds = 1 + below(g, 4);
    y->idle = y->seed % 8 == 1 || !below(g, 8);
    for (uint32_t i = 0; i < y->count; i++) {
        y->jobs[i].play = y;
        y->jobs[i].pinned = below(g, 4) < pinned;
        y->jobs[i].spins = below(g, 2) * below(g, 50'000);
    }
    if (y->count)
        draw_meeting(y, g);
}

/* The digest holds what the pool and its jobs take, and not the draws. */
static void note(rng_t *g, uint32_t x)
{
    g->inputs = (g->inputs ^ x) * 0x100000001b3ull;
}

static void note_play(const pool_play_t *y, rng_t *g)
{
    note(g, y->workers);
    note(g, y->count);
    note(g, y->rounds);
    for (uint32_t i = 0; i < y->count; i++) {
        note(g, y->jobs[i].spins);
        note(g, y->jobs[i].pinned + 2u * y->jobs[i].meets);
    }
}

static bool try_play(pool_play_t *y, rng_t *g)
{
    bool ok = true;

    draw(y, g);
    note_play(y, g);
    for (uint32_t i = 0; i < y->count; i++) {
        y->jobs[i].met = os_event_create();
        ok = ok && y->jobs[i].met;
    }
    if (ok)
        ok = pool_rules_play(y);
    else
        printf("model: FAIL: no event\n");
    reached[0] += y->meeting > 1;
    reached[1] += y->meeting > 1 && y->meeting == y->workers + 1;
    reached[3] += y->meeting > 1 && y->count <= y->workers;
    reached[4] += y->idle && y->count > 1 && y->workers >= y->count;
    reached[2] += !y->workers || y->count < 2;
    for (uint32_t i = 0; i < y->count; i++)
        os_event_free(y->jobs[i].met);
    return (ok);
}

/* Refuses 1 call of the create. A create that makes fewer gives a pool. */
static bool try_refused(const pool_play_t *y, rng_t *g)
{
    static const char *const CALLS[3] = { "calloc", "os_event_create",
        "os_thread_start" };
    const uint32_t makes[3] = { 3, y->workers + 1, y->workers };
    const uint32_t call = below(g, 3);
    const uint32_t at = 1 + below(g, makes[call] + 1);
    const bool want = at > makes[call] || y->wrong == WRONG_REFUSED;
    pool_t *p;

    note(g, call);
    note(g, at);
    sweep_refuse(CALLS[call], at);
    p = pool_create(y->workers, y->count, POOL_TEST_STACK);
    sweep_refuse(CALLS[call], 0);
    pool_destroy(p);
    if (want == (p != nullptr))
        return (true);
    if (!y->quiet)
        printf("model: seed %llu: FAIL: %u workers, call %u of %s refused: %s\n",
        (unsigned long long)y->seed, y->workers, at, CALLS[call],
        p ? "a pool" : "no pool");
    return (false);
}

static bool run_seed(uint64_t seed, pool_wrong_t wrong, bool quiet,
    uint64_t *drawn)
{
    pool_play_t y = { .seed = seed, .wrong = wrong, .quiet = quiet };
    rng_t g = { seed * 0x2545f4914f6cdd1dull, 0xcbf29ce484222325ull };
    const bool ok = try_play(&y, &g) && try_refused(&y, &g);

    *drawn = g.inputs;
    return (ok);
}

/* The digest of the numbers that a seed drew, for 64 seeds at most. */
static void print_inputs(uint64_t seeds)
{
    printf("inputs:");
    for (uint64_t i = 0; i < seeds && i < SEEDS; i++)
        printf(" %016llx", (unsigned long long)inputs[i]);
    printf("\n");
}

/* Tells how many of the words make a seed of the run fail. */
static void count_seen(uint64_t from, uint64_t seeds)
{
    uint64_t drawn;
    uint64_t s;
    uint32_t seen = 0;

    for (uint32_t k = 1; k < WRONGS; k++) {
        s = 0;
        while (s < seeds && run_seed(from + s, (pool_wrong_t)k, true, &drawn))
            s++;
        seen += s < seeds;
    }
    printf("model: false models that fail: %u of %u\n", seen, WRONGS - 1);
}

void pool_rules(char **words, int count)
{
    uint64_t from = 1;
    uint64_t seeds = 8;
    unsigned failed = 0;
    uint32_t wrong = WRONG_NOTHING;

    for (int i = 1; i < count; i++) {
        if (!strcmp(words[i], "--seeds") && i + 1 < count)
            seeds = strtoull(words[++i], nullptr, 10);
        else if (!strcmp(words[i], "--from") && i + 1 < count)
            from = strtoull(words[++i], nullptr, 10);
        else
            for (uint32_t k = 1; k < WRONGS; k++)
                wrong = strcmp(words[i], WORDS[k]) ? wrong : k;
    }
    memset(reached, 0, sizeof(reached));
    for (uint64_t s = 0; s < seeds; s++)
        failed += !run_seed(from + s, (pool_wrong_t)wrong, false,
            &inputs[s % SEEDS]);
    print_inputs(seeds);
    printf("model: reached a meeting %u\n", reached[0]);
    printf("model: reached a meeting of all threads %u\n", reached[1]);
    printf("model: reached a meeting with threads to spare %u\n", reached[3]);
    printf("model: reached a wait with workers to spare %u\n", reached[4]);
    printf("model: reached the caller alone %u\n", reached[2]);
    printf("model: seeds %llu to %llu: %llu passed, %u failed\n",
        (unsigned long long)from, (unsigned long long)(from + seeds - 1),
        (unsigned long long)(seeds - failed), failed);
    if (wrong == WRONG_NOTHING)
        count_seen(from, seeds);
}
