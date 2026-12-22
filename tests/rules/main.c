/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rows.h"
#include "rules.h"

static const struct {
    const char *name;
    rules_rule_fn_t run;
} RULES[] = {
    { "delta", rules_delta }, { "size", rules_size },
    { "determinism", rules_determinism }, { "refusal", rules_refusal }
};

typedef struct {
    uint64_t from;
    uint64_t seeds;
    const char *flag;
    uint32_t sizes;
} rules_plan_t;

static void read_words(int count, char **words, rules_plan_t *p)
{
    *p = (rules_plan_t){ 1, 8, nullptr, RULES_SIZES - 1 };
    for (int i = 2; i < count; i++) {
        if (!strcmp(words[i], "--seeds") && i + 1 < count)
            p->seeds = strtoull(words[++i], nullptr, 10);
        else if (!strcmp(words[i], "--from") && i + 1 < count)
            p->from = strtoull(words[++i], nullptr, 10);
        else if (!strcmp(words[i], "--large"))
            p->sizes = RULES_SIZES;
        else
            p->flag = words[i];
    }
}

static int run_rule(const char *name, rules_rule_fn_t run,
    const rules_plan_t *p)
{
    rules_try_t t = { .flag = p->flag, .sizes = p->sizes };
    uint64_t failed = 0;
    uint64_t lists;

    for (uint64_t s = p->from; s < p->from + p->seeds; s++) {
        t.seed = s;
        t.why[0] = '\0';
        lists = t.lists;
        printf("%s: seed %llu\n", name, (unsigned long long)s);
        if (run(&t)) {
            printf("%s: seed %llu: %llu list attaches taken\n", name,
                (unsigned long long)s, (unsigned long long)(t.lists - lists));
            continue;
        }
        failed++;
        printf("%s: seed %llu: FAIL: %s\n", name, (unsigned long long)s,
            t.why);
    }
    printf("%s: seeds %llu to %llu: %llu passed, %llu failed\n", name,
        (unsigned long long)p->from, (unsigned long long)(p->from + p->seeds
            - 1), (unsigned long long)(p->seeds - failed),
        (unsigned long long)failed);
    printf("%s: index changes %llu, writes refused %llu; applies refused "
        "%llu, merged %llu\n", name, (unsigned long long)t.changes,
        (unsigned long long)t.skipped, (unsigned long long)t.refused,
        (unsigned long long)t.merged);
    printf("%s: list attaches taken %llu\n", name,
        (unsigned long long)t.lists);
    printf("%s: list attaches refused %llu\n", name,
        (unsigned long long)t.lists_refused);
    printf("%s: writes refused for a reason other than a dead entity %llu"
        "\n", name, (unsigned long long)t.odd);
    printf("%s: frames on a world that does not hold the module statics "
        "%llu\n", name, (unsigned long long)t.foreign);
    return (failed ? 1 : 0);
}

static int run(int count, char **words)
{
    rules_plan_t p;

    read_words(count, words, &p);
    for (size_t i = 0; count > 1 && i < sizeof(RULES) / sizeof(*RULES); i++)
        if (!strcmp(words[1], RULES[i].name))
            return (run_rule(RULES[i].name, RULES[i].run, &p));
    printf("no rule '%s': the rules are delta, size, determinism, "
        "refusal\n", count > 1 ? words[1] : "");
    return (2);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    return (argc > 1 ? run(argc, argv) : rows_run(run));
}
