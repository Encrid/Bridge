/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cut.h"
#include "rules_cuts.h"
#include "rules_inputs.h"
#include "rules_run.h"
#include "rules_texts.h"

constexpr int CUTS_WORDS = 15;

/* The first part of each range but the first one. */
constexpr uint32_t FENCED_FROM = GUARDED_PARTS;
constexpr uint32_t HEDGED_FROM = FENCED_FROM + FENCED_PARTS;
constexpr uint32_t RAILED_FROM = HEDGED_FROM + HEDGED_PARTS;
constexpr uint32_t FRONTED_FROM = RAILED_FROM + RAILED_PARTS;
constexpr uint32_t BANKED_FROM = FRONTED_FROM + FRONTED_PARTS;
constexpr uint32_t WALLED_FROM = BANKED_FROM + BANKED_PARTS;
constexpr uint32_t MOATED_FROM = WALLED_FROM + WALLED_PARTS;
constexpr uint32_t GATED_FROM = MOATED_FROM + MOATED_PARTS;

/*
** Runs the words with the cut in the test build of Bridge: 1 is a fault, and
** CUT_CRASHED a crash. The run reads the documents if this one does.
*/
static int run_cut(const char *words, const char *cut, bool is_late)
{
    char text[128];
    char first[] = "--first";
    char option[] = "--cut";
    char name[64];
    char docs[] = "--docs";
    char folder[1024];
    char late[] = "--late";
    char *list[CUTS_WORDS] = { nullptr };
    int count = 1;

    snprintf(text, sizeof(text), "%s", words);
    snprintf(name, sizeof(name), "%s", cut);
    for (char *w = strtok(text, " "); w && count < CUTS_WORDS - 6;
        w = strtok(nullptr, " "))
        list[count++] = w;
    list[count++] = first;
    list[count++] = option;
    list[count++] = name;
    snprintf(folder, sizeof(folder), "%s", texts_folder() ? texts_folder()
        : "");
    list[count] = docs;
    list[count + 1] = folder;
    count += folder[0] ? 2 : 0;
    if (is_late)
        list[count++] = late;
    return (cut_pick(count, list, cut));
}

/*
** As run_cut. A crash says a line that [test] refusal of project.toml names, so
** that no false row can fail by it.
*/
static int run_whole(const char *words, const char *cut)
{
    const int got = run_cut(words, cut, false);

    if (got > 1)
        printf("Assertion failed: the run with the cut %s has no verdict\n",
            cut);
    return (got);
}

/*
** A run past its limit ends, a name that is no cut starts no run, and a run
** that fails only because it reached less than it says found no fault.
*/
static bool has_ends(rules_try_t *t, const char *words)
{
    const char *const flag = t->flag ? t->flag : "";
    const char *few = strcmp(flag, "reached") ? "delta --seeds 8 nolist"
        : "delta --seeds 8";

    if (run_cut(words, "none", strcmp(flag, "patient") != 0) != CUT_LATE)
        snprintf(t->why, sizeof(t->why), "a run past its limit goes on");
    else if (run_cut(words, strcmp(flag, "known") ? "gone" : "none", false)
        != CUT_CRASHED)
        snprintf(t->why, sizeof(t->why), "a name that is no cut runs");
    else if (run_cut(few, "none", false) != CUT_CRASHED)
        snprintf(t->why, sizeof(t->why), "a run that reached too little gives "
            "a verdict");
    return (!t->why[0]);
}

/* Whether the words have a flag: one that is no option and not its number. */
static bool has_flag(const char *words)
{
    const char *w = strchr(words, ' ');

    while (w && (w[1] == '-' || (w[1] >= '0' && w[1] <= '9')))
        w = strchr(w + 1, ' ');
    return (w != nullptr);
}

/*
** Seed n is row n of the share, and a seed past the last starts again at the
** first. The rule of the run finds a fault with the cut. That it finds none in
** the same build with no cut is the claim of guarded and the 8 rules after it.
** They run no part with a flag, so a row with one runs here with no cut too.
** A crash is no fault that a rule found: it makes the seed fail with the name of
** the cut, and the next seeds run. A run that passes its limit ends as a crash does, and
** seed 1 of each share makes 1 run pass it. With the flag none, no run has a cut. With patient
** that run has its whole limit, with known each name is a cut, and with reached
** each run reaches what it says.
*/
static bool run_share(rules_try_t *t, uint32_t share)
{
    static uint32_t last;
    const cuts_entry_t *cuts;
    const uint32_t count = (cuts_list(&cuts) + CUTS_SHARES - 1 - share)
        / CUTS_SHARES;
    const cuts_entry_t *c = &cuts[share + CUTS_SHARES
        * (t->seed ? (t->seed - 1) % count : 0)];
    const bool none = t->flag && !strcmp(t->flag, "none");
    int got;

    inputs_note_text(c->cut);
    last += t->seed == count;
    rules_need("the last cut of the share", last);
    if (t->seed == 1 && !has_ends(t, c->words))
        return (false);
    got = run_whole(c->words, none ? "none" : c->cut);
    if (got == 1 && (!has_flag(c->words) || !run_whole(c->words, "none")))
        return (true);
    if (got == 1) {
        snprintf(t->why, sizeof(t->why), "%s finds a fault with no cut too",
            c->words);
        return (false);
    }
    snprintf(t->why, sizeof(t->why), "%s %s the cut %s", c->words, got
        ? "crashes, is late or only reaches less with" : "does not notice",
        c->cut);
    return (false);
}

bool rules_cuts_first(rules_try_t *t)
{
    return (run_share(t, 0));
}

bool rules_cuts_second(rules_try_t *t)
{
    return (run_share(t, 1));
}

bool rules_cuts_third(rules_try_t *t)
{
    return (run_share(t, 2));
}

bool rules_cuts_fourth(rules_try_t *t)
{
    return (run_share(t, 3));
}

bool rules_cuts_fifth(rules_try_t *t)
{
    return (run_share(t, 4));
}

bool rules_cuts_sixth(rules_try_t *t)
{
    return (run_share(t, 5));
}

/*
** Seed n is part n of a range of the parts, with 1 of 4 of its seeds, and at
** least 2, or with those of its heap, or with all if each seed selects another
** fault. The rule memory needs a build whose calls of the system fail, so its
** parts do not run here. A flag names a cut that ends the program in the part,
** and then the seed fails.
*/
static bool run_part(rules_try_t *t, uint32_t from, uint32_t count)
{
    static uint32_t last;
    const rules_part_t *p;
    uint32_t few;
    char words[64];

    (void)rules_list_parts(&p);
    p += from + (t->seed - 1) % count;
    few = p->heap ? p->heap : p->seeds < 8 ? 1 + (p->seeds > 1)
        : 1 + (p->seeds - 1) / 4;
    inputs_note_text(p->part);
    snprintf(words, sizeof(words), "%s --seeds %u", p->part,
        p->each ? p->seeds : few);
    last += t->seed == count;
    rules_need("the last part of the range", last);
    if (!strcmp(p->rule, "memory")) {
        printf("%s: not run here: it needs calls of the system that fail\n",
            p->part);
        return (true);
    }
    if (!(t->flag ? run_cut(words, t->flag, false) : run_whole(words, "none")))
        return (true);
    snprintf(t->why, sizeof(t->why), "%s fails in the heap with guard pages",
        words);
    return (false);
}

/*
** The test build of Bridge acts as the one that ships, and it has a heap with
** guard pages: tests/support/guard.h. A read or a write past a block ends the
** program, and the seed fails with the name of the part. A byte that nobody
** wrote has a value that breaks the claim of the part.
*/
bool rules_guarded(rules_try_t *t)
{
    return (run_part(t, 0, GUARDED_PARTS));
}

/* The same claim for the next parts. */
bool rules_fenced(rules_try_t *t)
{
    return (run_part(t, FENCED_FROM, FENCED_PARTS));
}

/* The same claim for the parts after those. */
bool rules_hedged(rules_try_t *t)
{
    return (run_part(t, HEDGED_FROM, HEDGED_PARTS));
}

/* The same claim for the first parts of a type that changes. */
bool rules_railed(rules_try_t *t)
{
    return (run_part(t, RAILED_FROM, RAILED_PARTS));
}

/* The same claim for the last parts of a type that changes. */
bool rules_fronted(rules_try_t *t)
{
    return (run_part(t, FRONTED_FROM, FRONTED_PARTS));
}

/* The same claim for the rules of a reload and of the world. */
bool rules_banked(rules_try_t *t)
{
    return (run_part(t, BANKED_FROM, BANKED_PARTS));
}

/* The same claim for the parts from the filters to a doom. */
bool rules_walled(rules_try_t *t)
{
    return (run_part(t, WALLED_FROM, WALLED_PARTS));
}

/* The same claim for the parts from the modules to the settings. */
bool rules_moated(rules_try_t *t)
{
    return (run_part(t, MOATED_FROM, MOATED_PARTS));
}

/* The same claim for the last parts, but not for those that run parts. */
bool rules_gated(rules_try_t *t)
{
    return (run_part(t, GATED_FROM, GATED_PARTS));
}
