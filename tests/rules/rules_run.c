/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_plan.h"
#include "rules_run.h"
#include "rules_texts.h"

constexpr uint32_t NEEDS = 128;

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

/* A part that runs the seeds of others drops what they told. */
void rules_drop_needs(void)
{
    need_count = 0;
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
** tells a failure fails, also when it answers true.
*/
static bool run_seed(const char *name, rules_rule_fn_t run, rules_try_t *t,
    uint32_t slot)
{
    bool good;

    t->why[0] = '\0';
    printf("%s: seed %llu\n", name, (unsigned long long)t->seed);
    inputs_start();
    good = run(t) && !t->why[0];
    if (good && plan_heard.strange)
        snprintf(t->why, sizeof(t->why), "a system sees another access or a wrong index");
    good = good && !plan_heard.strange;
    plan_heard.strange = 0;
    inputs_end(slot);
    if (!good)
        printf("%s: seed %llu: FAIL: %s\n", name, (unsigned long long)t->seed,
            t->why);
    return (good);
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
    inputs_open();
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
    failed += !texts_known(name);
    if (!host_is_alone()) {
        printf("%s: FAIL: a backend stays after its world\n", name);
        failed++;
    }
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
