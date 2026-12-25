/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_plan.h"
#include "rules_run.h"

/*
** The parts whose phases make the calls of a module. The part called makes
** each call of the entry table that a phase allows. The others give what the
** end of a phase does: its barriers, its lists, its observers and its log.
*/
static const struct {
    const char *part;
    uint32_t seeds;
} STILL[] = {
    { "world", 2 }, { "phase", 3 }, { "answers", 57 }, { "turns", 9 },
    { "slices", 4 }, { "log", 4 }, { "ring", 2 }, { "posts", 8 },
    { "clone", 6 }, { "match", 12 }, { "full", 1 }, { "room", 1 },
    { "emptied", 12 }, { "filtered", 4 }, { "aging", 1 },
    { "gaps", 16 }, { "outgrown", 1 }, { "heard", 8 }, { "written", 4 },
    { "strayed", 8 }, { "mapped", 446 }, { "called", 204 }
};

constexpr uint32_t PARTS = sizeof(STILL) / sizeof(*STILL);

/*
** Bridge allocates nothing in a phase: docs/extern/bridge.h.md. Seed n runs
** part n of the list with its seeds. In each phase, the first call of each
** function of the system that gives a block or a thread is refused, and there
** must be none. With the flag takes, a call of the host that allocates counts
** as a part of the phase.
*/
bool rules_still(rules_try_t *t)
{
    static uint32_t last;
    const uint32_t which = (uint32_t)((t->seed - 1) % PARTS);
    const char *part = STILL[which].part;
    rules_try_t one = { .first = 1, .sizes = 1 };
    bool ok = true;

    inputs_still = (inputs_still_t){ .on = true,
        .lies = t->flag && !strcmp(t->flag, "takes") };
    for (uint32_t i = 1; ok && i <= STILL[which].seeds; i++) {
        one.seed = i;
        ok = rules_find(part)(&one);
        plan_heard.strange = 0;
        if (inputs_still.taken)
            ok = kept_fail(t, "%s: seed %u: a phase allocates", part, i);
        else if (!ok)
            (void)kept_fail(t, "%s: seed %u: %.400s", part, i, one.why);
    }
    inputs_still.on = false;
    printf("still: %s: %u phases\n", part, inputs_still.phases);
    rules_drop_needs();
    last += which == PARTS - 1 && inputs_still.phases;
    rules_need("the last part of the list", last);
    return (ok && (inputs_still.phases || kept_fail(t, "%s: no phase",
        part)));
}
