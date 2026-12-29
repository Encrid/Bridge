/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rows.h"
#include "cut.h"
#include "rules_kept.h"
#include "rules_run.h"
#include "rules_texts.h"

static const rules_entry_t RULES[] = {
    { "delta", rules_delta }, { "size", rules_size },
    { "determinism", rules_determinism }
};

static void read_words(int count, char **words, rules_plan_t *p)
{
    *p = (rules_plan_t){ .from = 1, .seeds = 8, .sizes = RULES_SIZES - 1 };
    for (int i = 2; i < count; i++) {
        if (!strcmp(words[i], "--seeds") && i + 1 < count)
            p->seeds = strtoull(words[++i], nullptr, 10);
        else if (!strcmp(words[i], "--from") && i + 1 < count)
            p->from = strtoull(words[++i], nullptr, 10);
        else if (!strcmp(words[i], "--file") && i + 1 < count)
            p->file = words[++i];
        else if (!strcmp(words[i], "--docs") && i + 1 < count)
            p->docs = words[++i];
        else if (!strcmp(words[i], "--cut") && i + 1 < count)
            p->cut = words[++i];
        else if (!strcmp(words[i], "--build") && i + 1 < count)
            (void)cut_build(words[++i]);
        else if (!strcmp(words[i], "--large"))
            p->sizes = RULES_SIZES;
        else if (!strcmp(words[i], "--half"))
            p->half = true;
        else if (!strcmp(words[i], "--more"))
            p->more = true;
        else if (!strcmp(words[i], "--first"))
            p->first = true;
        else
            p->flag = words[i];
    }
}

static const rules_area_fn_t AREAS[] = {
    rules_area_image,
    rules_area_reload,
    rules_area_load,
    rules_area_schedule,
    rules_area_read,
    rules_area_abi,
    rules_area_world
};

rules_rule_fn_t rules_find(const char *name)
{
    const rules_entry_t *e;
    uint32_t n;

    for (size_t i = 0; i < sizeof(RULES) / sizeof(*RULES); i++)
        if (!strcmp(name, RULES[i].name))
            return (RULES[i].run);
    for (size_t a = 0; a < sizeof(AREAS) / sizeof(*AREAS); a++) {
        n = AREAS[a](&e);
        for (uint32_t i = 0; i < n; i++)
            if (!strcmp(name, e[i].name))
                return (e[i].run);
    }
    return (nullptr);
}

/*
** The last line of a run that finds no fault names the rule. The rules that run
** parts run them with --first, and the digests of a case are only its own.
*/
static int end(const char *rule, const rules_plan_t *p, int status)
{
    if (!p->first)
        inputs_print();
    if (!status)
        printf("the rule %s holds\n", rule);
    return (status);
}

/*
** Runs each part of the rule with its fixed seeds, then those of the file. With
** --more the seeds of the file are all, so a rule can have 2 cases.
*/
static int run_whole(const char *rule, rules_plan_t *p)
{
    static uint64_t more[RULES_FILE];
    const rules_part_t *parts;
    const uint32_t count = rules_list_parts(&parts);
    const uint32_t seeds = p->file ? rules_read_seeds(p->file, more) : 0;
    uint32_t ran = 0;
    int status = (p->file || p->more) && !seeds;
    int got;

    if (status)
        printf("no seed in the file %s\n", p->file ? p->file : "");
    for (uint32_t i = 0; i < count; i++) {
        if (strcmp(parts[i].rule, rule))
            continue;
        ran++;
        p->seeds = p->more ? 0 : parts[i].seeds;
        got = rules_run_part(parts[i].part, rules_find(parts[i].part), p,
            more, seeds);
        status = got == 1 || !status ? got : status;
    }
    if (!status && !rules_move_all(rule))
        status = RULES_UNREACHED;
    if (!ran)
        printf("no rule '%s'\n", rule);
    return (ran ? end(rule, p, status) : 2);
}

/*
** The words are rule <rule>, or the name of 1 part. A run of 1 part with no
** fault names its rule too, so a false variant fails only by a fault.
*/
static int run(int count, char **words)
{
    const char *name = count > 1 ? words[1] : "";
    const rules_part_t *part = rules_find_part(name);
    rules_rule_fn_t fn;
    rules_plan_t p;
    int picked;

    read_words(count, words, &p);
    picked = p.cut ? cut_pick(count, words, p.cut) : -1;
    if (picked >= 0)
        return (picked);
    if ((!p.cut || !strcmp(p.cut, "none")) && !rules_can_all())
        return (2);
    if (p.docs && !texts_open(p.docs, p.half)) {
        printf("no messages in the documents of %s\n", p.docs);
        return (2);
    }
    if (count > 2 && !strcmp(name, "rule")) {
        p.flag = nullptr;
        return (run_whole(words[2], &p));
    }
    fn = rules_find(name);
    if (fn)
        return (end(part ? part->rule : name, &p, rules_run_part(name, fn,
            &p, nullptr, 0)));
    printf("no rule '%s'\n", name);
    return (2);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    texts_call_here();
    return (argc > 1 ? run(argc, argv) : rows_run(run));
}
