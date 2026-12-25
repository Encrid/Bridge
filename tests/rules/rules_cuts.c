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

constexpr int CUTS_WORDS = 14;

/*
** Runs the words with the cut in the test build of Bridge: 1 is a fault, and
** CUT_CRASHED a crash. The run reads the documents if this one does.
*/
static int run_cut(const char *words, const char *cut)
{
    char text[128];
    char first[] = "--first";
    char option[] = "--cut";
    char name[64];
    char docs[] = "--docs";
    char folder[1024];
    char *list[CUTS_WORDS] = { nullptr };
    int count = 1;

    snprintf(text, sizeof(text), "%s", words);
    snprintf(name, sizeof(name), "%s", cut);
    for (char *w = strtok(text, " "); w && count < CUTS_WORDS - 5;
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
    return (cut_pick(count, list, cut));
}

/*
** Seed n is cut n of the table, and a seed past the last starts again at the
** first. The rule of the run finds a fault with the cut. That it finds none in
** the same build with no cut is the claim of the rule guarded. A crash is no
** fault that a rule found: it makes the seed fail with the name of the cut, and
** the next seeds run. With the flag none, no run has a cut.
*/
bool rules_cuts(rules_try_t *t)
{
    static uint32_t last;
    const cuts_entry_t *cuts;
    const uint32_t count = cuts_list(&cuts);
    const cuts_entry_t *c = &cuts[t->seed ? (t->seed - 1) % count : 0];
    const bool none = t->flag && !strcmp(t->flag, "none");
    int got;

    inputs_note_text(c->cut);
    last += t->seed == count;
    rules_need("the last cut of the table", last);
    got = run_cut(c->words, none ? "none" : c->cut);
    if (got == 1)
        return (true);
    snprintf(t->why, sizeof(t->why), "%s %s the cut %s", c->words, got
        ? "crashes with" : "does not notice", c->cut);
    return (false);
}

/*
** The test build of Bridge acts as the one that ships, and it has a heap with
** guard pages: tests/support/guard.h. Seed n is part n of the rules, with 1 of 2 of its
** seeds. A read or a write past a block ends the program, and the seed fails
** with the name of the part. A byte that nobody wrote has a value that breaks
** the claim of the part. With the flag past, the run has a cut that reads 1
** place past a block.
*/
bool rules_guarded(rules_try_t *t)
{
    static uint32_t last;
    const rules_part_t *parts;
    const uint32_t count = rules_list_parts(&parts) - 2;
    const rules_part_t *p = &parts[(t->seed - 1) % count];
    const bool past = t->flag && !strcmp(t->flag, "past");
    char words[64];

    if (past)
        p = rules_find_part("heir");
    inputs_note_text(p->part);
    snprintf(words, sizeof(words), "%s --seeds %u", p->part, past
        ? 8 : 1 + (uint32_t)p->seeds / 2);
    last += t->seed == count || past;
    rules_need("the last part of the rules", last);
    if (!run_cut(words, past ? "read_past" : "none"))
        return (true);
    snprintf(t->why, sizeof(t->why), "%s fails in the heap with guard pages",
        words);
    return (false);
}
