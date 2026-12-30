/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cut.h"
#include "rules_plan.h"
#include "rules_run.h"
#include "rules_texts.h"

constexpr uint32_t NEEDS = 128;

/*
** What the worlds of a seed are, by the last 3 bits of it: vast, far or both,
** rules_plan.h, plan_room_t, and whether they go back: rules_inputs_back.c. The
** seeds 1 and 2 have each of the 3 in 1 of them, as many parts run no more. The
** world of seed 2 goes back with its types in 2 words, and that of 6 with a vast
** budget. Those of 4, 5 and 8 are plain. In
** seed 5, no law takes an image between 2 reloads of a pair:
** rules_inputs_since.c.
*/
constexpr uint32_t VAST = 1u << 1 | 1u << 6 | 1u << 7;
constexpr uint32_t FAR = 1u << 2 | 1u << 3 | 1u << 7;
constexpr uint32_t BACK = 1u << 2 | 1u << 6;
constexpr uint32_t CALM = 1u << 5;

static struct {
    const char *what;
    uint64_t count;
    uint64_t told;
    uint64_t last;
} needs[NEEDS];
static uint32_t need_count;

/* How many seeds of the part began, and whether one of them runs. */
static uint64_t begun;
static bool running;

/* What the worlds of all parts of this run did: rules_inputs.h. */
static uint64_t ways[INPUTS_WAYS];

/* The seeds of a part whose worlds go back, and those of them that stay. */
static uint32_t backs;
static uint32_t stays;

/* The worlds of a part that ran again from before their reloads. */
static uint64_t older;

static const char *const WAYS[INPUTS_WAYS] = { "went back",
    "went on by a delta", "waited", "ran again",
    "ran again from before their reloads", "refused that image",
    "had other modules at their end" };

/*
** A part tells here how often it reached what it must reach. A part whose
** fixed seeds reach it 0 times fails: such a part checks less than it says. So
** does one with a seed that does not tell it, since a need that stands inside
** the branch that it asks for is silent when no seed reaches the branch. A run
** with only the seeds of its file need not reach each of them.
*/
void rules_need(const char *what, uint64_t count)
{
    uint32_t i = 0;

    while (i < need_count && strcmp(needs[i].what, what))
        i++;
    if (i == NEEDS) {
        printf("no room for the need: %s\n", what);
        abort();
    }
    if (i == need_count) {
        needs[i] = (typeof(needs[i])){ .what = what };
        need_count++;
    }
    needs[i].count = count;
    needs[i].told += running && needs[i].last != begun;
    needs[i].last = begun;
}

uint32_t rules_turn(uint64_t seed)
{
    return ((uint32_t)(seed ^ seed >> 2));
}

static bool reaches_all(const char *name, bool fixed)
{
    bool all = true;

    for (uint32_t i = 0; i < need_count; i++) {
        printf("%s: %s: %llu\n", name, needs[i].what,
            (unsigned long long)needs[i].count);
        if (fixed && !needs[i].count)
            printf("no seed reached, in the part %s: %s\n", name,
                needs[i].what);
        if (needs[i].told && needs[i].told != begun)
            printf("a need of the part %s that only %llu of %llu seeds tell: %s\n", name,
                (unsigned long long)needs[i].told, (unsigned long long)begun,
                needs[i].what);
        all = all && (needs[i].count || !fixed) && (!needs[i].told
            || needs[i].told == begun);
    }
    return (all);
}

/*
** Runs 1 seed, and folds its inputs into the digest number slot. A part that
** tells a failure fails, also when it answers true. So does one whose phases
** take memory or a thread, which only the test build can see.
*/
static bool run_seed(const char *name, rules_rule_fn_t run, rules_try_t *t,
    uint32_t slot)
{
    const uint32_t taken = cut_taken();
    const uint32_t kind = 1u << (t->seed & 7);
    const char *broken;
    bool good;

    t->why[0] = '\0';
    printf("%s: seed %llu\n", name, (unsigned long long)t->seed);
    plan_room.vast = VAST & kind;
    plan_room.far = FAR & kind;
    plan_room.leaves = false;
    if (plan_room.vast)
        plan_drop_libraries();
    plan_forget();
    cut_begin();
    inputs_start();
    inputs_start_orphans();
    inputs_go_on(BACK & kind);
    inputs_start_calm(CALM & kind);
    begun++;
    running = true;
    good = run(t) && !t->why[0];
    running = false;
    backs += (BACK & kind) != 0;
    stays += inputs_take_stay() && BACK & kind;
    broken = inputs_take_broken();
    if (good && broken[0])
        snprintf(t->why, sizeof(t->why), "%s", broken);
    good = good && !broken[0];
    if (good && plan_heard.strange)
        snprintf(t->why, sizeof(t->why), "a system sees another access or a wrong index");
    good = good && !plan_heard.strange;
    if (good && cut_taken() != taken)
        snprintf(t->why, sizeof(t->why), "a phase or its barrier takes memory");
    good = good && cut_taken() == taken;
    plan_heard.strange = 0;
    inputs_end(slot);
    if (!good)
        printf("%s: seed %llu: FAIL: %s\n", name, (unsigned long long)t->seed,
            t->why);
    return (good);
}

/*
** Tells how many phases a part ran. A part that runs none states idle, so the
** claim on the memory of a phase is never empty without a word. A run that
** failed can stop before its first phase.
*/
static bool runs_phases(const char *name, const rules_part_t *part,
    bool failed)
{
    const uint32_t ran = inputs_take_phases();

    printf("%s: %u phases\n", name, ran);
    if (failed || !part || (ran != 0) != part->idle)
        return (true);
    printf("no seed reached, in the part %s: %s\n", name, ran
        ? "no phase at all" : "a phase");
    return (false);
}

/*
** Tells what the worlds of a part did for the claims that move a world. A part
** that runs phases must have a world that goes back, or call inputs_stay in
** each seed whose worlds go back.
*/
static void tell_ways(const char *name, const rules_part_t *part)
{
    uint64_t back = 0;
    uint64_t n;

    printf("%s: worlds that", name);
    for (uint32_t i = 0; i < INPUTS_WAYS; i++) {
        n = inputs_take_ways(i);
        ways[i] += n;
        back += i == INPUTS_BACK ? n : 0;
        older = i == INPUTS_OLDER ? n : older;
        printf("%s %s: %llu", i ? "," : "", WAYS[i], (unsigned long long)n);
    }
    printf("\n");
    if (part && !part->idle && (!backs || stays < backs))
        rules_need("a world that goes back", back);
}

/* What the reloads of a part did until now, as the row of a part states it. */
static uint32_t find_reloads(const char *name, uint64_t same[2],
    uint64_t ended[3])
{
    uint32_t found = inputs_tell_peers(name, same) ? RULES_RELOADS : 0;

    found |= inputs_tell_orphans(name, ended) ? RULES_ORPHANS : 0;
    found |= ended[1] + ended[2] ? RULES_LONE : 0;
    found |= older + inputs_get_ways(INPUTS_OLDER) ? RULES_OLDER : 0;
    return (found);
}

/*
** Tells what became of the reloads of a part, and of its ways with orphans. The
** needs stand for what the part states, so they are there also when nothing of
** it began. A part that does more than it states is told too: else the row would
** be silent when that ends. Only the seeds of the row decide that, and they did
** what fixed says.
*/
static bool tell_reloads(const char *name, const rules_part_t *part,
    uint32_t fixed)
{
    const uint32_t stated = part ? part->reloads : 0;
    uint64_t same[2];
    uint64_t ended[3];
    const uint32_t found = find_reloads(name, same, ended);

    if (stated & RULES_OLDER)
        rules_need("a world that runs again from before its reloads", older);
    if (stated & RULES_RELOADS)
        rules_need("a reload after which a new world takes the image", same[0]);
    if (stated & RULES_ORPHANS) {
        rules_need("a reload of a world with orphans", ended[0]);
        rules_need("a new world after a reload with orphans", same[1]);
    }
    if (stated & RULES_LONE) {
        rules_need("a singleton with no module whose number is compared after "
            "the reload", ended[1]);
        rules_need("a singleton with only a finder whose number is compared "
            "after the reload", ended[2]);
    }
    if (found & ~stated)
        printf("the row of the part %s states %u of its reloads, and they do "
            "%u\n", name, stated, found);
    return (!(fixed & ~stated));
}

/*
** The parts of each of these rules together move their worlds in each way. The
** other rules have no phase, or their claim is another one: docs/tests/rules.md.
*/
bool rules_move_all(const char *rule)
{
    static const char *const MOVES[] = { "world", "filtered", "room",
        "unload", "modules", "phase", "peers" };
    bool all = true;

    for (size_t i = 0; i < sizeof(MOVES) / sizeof(*MOVES); i++)
        for (uint32_t k = 0; !strcmp(MOVES[i], rule) && k < INPUTS_DUE; k++) {
            if (!ways[k])
                printf("no seed reached, in the rule %s: a world that %s\n",
                    rule, WAYS[k]);
            all = all && ways[k];
        }
    return (all);
}

/*
** Runs the seeds of the plan and then the count seeds of more. A digest of the
** output is of 1 seed of more, or of 1 seed of the plan if more has none. All
** the inputs of the part must not be the same. A run with a cut or a flag is a
** false variant, so it stops at its first failed seed. Gives 0, 1 for a failed
** seed, and RULES_UNREACHED for a part that only checks less than it says.
*/
int rules_run_part(const char *name, rules_rule_fn_t run,
    const rules_plan_t *p, const uint64_t *more, uint32_t count)
{
    const rules_part_t *part = rules_find_part(name);
    const bool whole = part && p->from == 1 && p->seeds >= part->seeds;
    rules_try_t t = { .first = p->from, .flag = p->flag, .sizes = p->sizes };
    const bool stops = p->first || p->cut || p->flag;
    uint64_t failed = 0;
    uint64_t same[2];
    uint64_t ended[3];
    uint32_t fixed = 0;
    bool states;

    need_count = 0;
    begun = 0;
    backs = stays = older = 0;
    plan_room = (plan_room_t){};
    inputs_open();
    (void)inputs_take_phases();
    for (uint64_t i = 0; i < p->seeds && !(stops && failed); i++) {
        t.seed = p->from + i;
        failed += !run_seed(name, run, &t, (uint32_t)(count ? i % count : i));
        if (whole && i + 1 == part->seeds)
            fixed = find_reloads(nullptr, same, ended);
    }
    for (uint32_t i = 0; i < count && !(stops && failed); i++) {
        t.seed = more[i];
        failed += !run_seed(name, run, &t, i);
    }
    printf("%s: seeds %llu to %llu and %u more: %llu failed\n", name,
        (unsigned long long)p->from, (unsigned long long)(p->from + p->seeds
            - 1), count, (unsigned long long)failed);
    plan_drop_libraries();
    failed += !texts_known(name);
    tell_ways(name, part);
    states = tell_reloads(name, part, fixed);
    if (!host_is_alone()) {
        printf("%s: FAIL: a backend stays after its world\n", name);
        failed++;
    }
    if (cut_held()) {
        printf("%s: FAIL: %lld bytes of the reservations stay after their "
            "world\n", name, (long long)cut_held());
        failed++;
    }
    if (cut_heap()) {
        printf("%s: FAIL: %lld bytes of the blocks stay after their world\n",
            name, (long long)cut_heap());
        failed++;
    }
    if (cut_lent()) {
        printf("%s: FAIL: %d events and threads stay after their world\n",
            name, (int)cut_lent());
        failed++;
    }
    if (!runs_phases(name, part, failed != 0))
        return (RULES_UNREACHED);
    if (plan_room.all)
        rules_need("a world with room for far more tables than it has",
            plan_room.wide);
    if (!inputs_differ())
        printf("no seed reached, in the part %s: other inputs\n", name);
    else if (failed || !(whole || p->more)
        || (reaches_all(name, whole) && states))
        return (failed != 0);
    return (failed ? 1 : RULES_UNREACHED);
}

uint32_t rules_read_seeds(const char *path, uint64_t *seeds)
{
    FILE *f = fopen(path, "r");
    unsigned long long one;
    uint32_t count = 0;

    while (f && count < RULES_FILE && fscanf(f, "%llu", &one) == 1)
        seeds[count++] = one;
    if (f)
        fclose(f);
    return (count);
}
