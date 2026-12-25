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

constexpr int CUTS_WORDS = 12;

/*
** Runs the words with the cut in the test build of Bridge: 1 is a fault, and
** CUT_CRASHED a crash.
*/
static int run_cut(const char *words, const char *cut)
{
    char text[128];
    char first[] = "--first";
    char option[] = "--cut";
    char name[64];
    char *list[CUTS_WORDS] = { nullptr };
    int count = 1;

    snprintf(text, sizeof(text), "%s", words);
    snprintf(name, sizeof(name), "%s", cut);
    for (char *w = strtok(text, " "); w && count < CUTS_WORDS - 3;
        w = strtok(nullptr, " "))
        list[count++] = w;
    list[count++] = first;
    list[count++] = option;
    list[count++] = name;
    return (cut_pick(count, list, cut));
}

/*
** Seed n is cut n of the table, and a seed past the last starts again at the
** first. The rule of the run finds a fault with the cut, and none in the same
** build with no cut. A crash is no fault that a rule found: it makes the seed
** fail with the name of the cut, and the next seeds run. With the flag none, no
** run has a cut.
*/
bool rules_cuts(rules_try_t *t)
{
    static const char *good;
    static uint32_t last;
    const cuts_entry_t *cuts;
    const uint32_t count = cuts_list(&cuts);
    const cuts_entry_t *c = &cuts[t->seed ? (t->seed - 1) % count : 0];
    const bool none = t->flag && !strcmp(t->flag, "none");
    int got;

    inputs_note_text(c->cut);
    if ((!good || strcmp(good, c->words)) && run_cut(c->words, "none")) {
        snprintf(t->why, sizeof(t->why), "%s finds a fault with no cut",
            c->words);
        return (false);
    }
    good = c->words;
    last += t->seed == count;
    rules_need("the last cut of the table", last);
    got = run_cut(c->words, none ? "none" : c->cut);
    if (got == 1)
        return (true);
    snprintf(t->why, sizeof(t->why), "%s %s the cut %s", c->words, got
        ? "crashes with" : "does not notice", c->cut);
    return (false);
}
