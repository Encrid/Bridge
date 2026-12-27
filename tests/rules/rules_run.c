/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cut.h"
#include "rules_plan.h"
#include "rules_run.h"
#include "rules_texts.h"

constexpr uint32_t NEEDS = 128;

/* 1 of so many seeds in a row is vast: rules_plan.h, plan_room_t. */
constexpr uint32_t VAST = 4;

static struct {
    const char *what;
    uint64_t count;
} needs[NEEDS];
static uint32_t need_count;

/*
** A part tells here how often it reached what it must reach. A part whose
** fixed seeds reach it 0 times fails: such a part checks less than it says.
*/
void rules_need(const char *what, uint64_t count)
{
    uint32_t i = 0;

    while (i < need_count && strcmp(needs[i].what, what))
        i++;
    if (i == need_count && need_count < NEEDS)
        needs[need_count++].what = what;
    if (i < NEEDS)
        needs[i].count = count;
}

static bool reaches_all(const char *name)
{
    bool all = true;

    for (uint32_t i = 0; i < need_count; i++) {
        printf("%s: %s: %llu\n", name, needs[i].what,
            (unsigned long long)needs[i].count);
        if (!needs[i].count)
            printf("no seed reached, in the part %s: %s\n", name,
                needs[i].what);
        all = all && needs[i].count;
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
    const char *broken;
    bool good;

    t->why[0] = '\0';
    printf("%s: seed %llu\n", name, (unsigned long long)t->seed);
    plan_room.vast = t->seed % VAST == 2;
    plan_room.far = t->seed % VAST == 3;
    plan_room.leaves = false;
    if (plan_room.vast)
        plan_drop_libraries();
    inputs_start();
    inputs_go_on(t->seed);
    good = run(t) && !t->why[0];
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

    need_count = 0;
    plan_room = (plan_room_t){};
    inputs_open();
    (void)inputs_take_phases();
    for (uint64_t i = 0; i < p->seeds && !(stops && failed); i++) {
        t.seed = p->from + i;
        failed += !run_seed(name, run, &t, (uint32_t)(count ? i % count : i));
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
    if (!host_is_alone()) {
        printf("%s: FAIL: a backend stays after its world\n", name);
        failed++;
    }
    if (!runs_phases(name, part, failed != 0))
        return (RULES_UNREACHED);
    if (plan_room.all)
        rules_need("a world with room for far more tables than it has",
            plan_room.wide);
    if (!inputs_differ())
        printf("no seed reached, in the part %s: other inputs\n", name);
    else if (failed || !whole || reaches_all(name))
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
