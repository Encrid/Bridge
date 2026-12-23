/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

/*
** Rule: two modules write lists in one phase, with no order between them.
** The barrier takes the runs of the modules in the order of their turns.
** Within a level, the system of the module that loaded first has the lower
** turn. In frame 1 one system of each module writes, both in level 0, so the
** heap gives the blocks of the first module first, on any number of threads.
** Each seed picks the threads, 1 to 4, and the module that loads first. It
** claims that in frame 1 each block of the first module lies below each
** block of the second, and that the offsets of each frame are those of the
** same world on 1 thread.
*/

constexpr uint32_t PLACE_SEEDS = 8;
constexpr uint32_t PLACE_FRAMES = 4;

typedef struct {
    uint32_t at[2][PLACE_FRAMES];
    uint32_t low[2][PLACE_FRAMES];
    uint32_t high[2][PLACE_FRAMES];
    uint32_t frames[2];
    uint32_t lows[2];
} place_seen_t;

static const char *const IDENTITY[2] = { "place:box@0.1.0",
    "place:crate@0.1.0" };
static const char *const FILE_OF[2] = { "place-low", "place-crate" };

static void hear_place(void *ud, const bridge_record_t *r)
{
    place_seen_t *s = ud;
    uint32_t m = r->identity && !strcmp(r->identity, IDENTITY[1]);

    if (!r->identity || !r->system || strcmp(r->system, "show"))
        return;
    if (r->len == 2 && !memcmp(r->text, "at", 2) && s->frames[m]
        < PLACE_FRAMES)
        s->at[m][s->frames[m]++] = r->arg[0];
    if (r->len == 3 && !memcmp(r->text, "low", 3) && s->lows[m]
        < PLACE_FRAMES) {
        s->low[m][s->lows[m]] = r->arg[0];
        s->high[m][s->lows[m]++] = r->arg[1];
    }
}

static bool run_world(host_t *h, uint32_t threads, uint32_t first,
    place_seen_t *s)
{
    bridge_config_t cfg = h->cfg;
    bridge_artifact_t a;
    bridge_world_t *w;
    bool loaded = true;

    memset(s, 0, sizeof(*s));
    cfg.budget.heap = 4096;
    cfg.threads = threads;
    w = bridge_create(&cfg, hear_place, s);
    if (!w)
        return (false);
    for (uint32_t k = 0; k < 2; k++) {
        test_state_guarded(&a, IDENTITY[first ^ k], FILE_OF[first ^ k]);
        a.cfg.spawns = 16;
        loaded &= bridge_load(w, &a) == 0;
    }
    host_run_frames_unsaid(w, (int)PLACE_FRAMES);
    host_check_image(w);
    (void)bridge_destroy(w);
    return (loaded && s->frames[0] == PLACE_FRAMES
        && s->frames[1] == PLACE_FRAMES && s->lows[0] && s->lows[1]);
}

static bool same_offsets(const place_seen_t *a, const place_seen_t *b)
{
    return (!memcmp(a->at, b->at, sizeof(a->at)));
}

static uint64_t next_seed(uint64_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 7;
    *state ^= *state << 17;
    return (*state);
}

static uint32_t try_seed(host_t *h, uint64_t seed, const place_seen_t *ref,
    uint32_t reached[4])
{
    uint64_t state = seed * 0x9e3779b97f4a7c15u + 1;
    uint32_t threads = 1 + (uint32_t)(next_seed(&state) % 4);
    uint32_t first = (uint32_t)(next_seed(&state) % 2);
    place_seen_t s;
    bool ran = run_world(h, threads, first, &s);
    bool ordered = ran && s.high[first][0] < s.low[first ^ 1][0];
    bool same = ran && same_offsets(&s, &ref[first]);

    reached[threads > 1] += 1;
    reached[2 + first] += 1;
    printf("heap: seed %llu: threads %u, first %s: ran %s, in place order "
        "%s, same as 1 thread %s\n", (unsigned long long)seed, threads,
        IDENTITY[first], ran ? "yes" : "no", ordered ? "yes" : "no",
        same ? "yes" : "no");
    if (ran && ordered && same)
        return (0);
    printf("heap: seed %llu: FAIL\n", (unsigned long long)seed);
    return (1);
}

void test_place_rule(host_t *h)
{
    place_seen_t ref[2];
    uint32_t reached[4] = {};
    uint32_t failed = 0;
    static const char *const KIND[4] = { "threads 1", "threads 2 to 4",
        "box first", "crate first" };

    if (!run_world(h, 1, 0, &ref[0]) || !run_world(h, 1, 1, &ref[1])) {
        printf("heap: FAIL: a world on 1 thread did not run\nalive\n");
        return;
    }
    for (uint64_t seed = 1; seed <= PLACE_SEEDS; seed++)
        failed += try_seed(h, seed, ref, reached);
    for (uint32_t k = 0; k < 4; k++) {
        printf("heap: reached %s %u\n", KIND[k], reached[k]);
        if (!reached[k])
            printf("heap: FAIL: no seed reached %s\n", KIND[k]);
    }
    printf("heap: seeds 1 to %u: %u passed, %u failed\nalive\n", PLACE_SEEDS,
        PLACE_SEEDS - failed, failed);
}
