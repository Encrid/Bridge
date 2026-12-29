/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cut.h"
#include "bridge_cut_test.h"
#include "guard.h"
#include "host.h"

const char *cut_build(const char *set)
{
    return (set);
}

static _Atomic uint32_t begun;

void cut_begin(void)
{
    begun++;
}

uint64_t cut_work(void)
{
    return (bridge_work_done());
}

void cut_close(bool closed)
{
    guard_close(closed);
}

uint32_t cut_taken(void)
{
    return (guard_taken());
}

int64_t cut_held(void)
{
    return (guard_held());
}

int64_t cut_heap(void)
{
    return (guard_heap());
}

int32_t cut_lent(void)
{
    return (guard_lent());
}

bool cut_limit(uint64_t most)
{
    guard_limit(most);
    return (true);
}

uint64_t cut_refused(void)
{
    return (guard_refused());
}

bool cut_hollow(bool hollow)
{
    guard_hollow(hollow);
    return (guard_is_hollow(GUARD_VAST) == hollow);
}

bool cut_can(void)
{
    return (true);
}

/* Sets how far a barrier moves the tick. Gives whether this build can. */
bool cut_ticks(uint32_t step)
{
    bridge_ticks_set(step);
    return (bridge_ticks_step() == step);
}

/* Sets how far a publish moves the count of a module, as cut_ticks. */
bool cut_publishes(uint32_t step)
{
    bridge_publishes_set(step);
    return (bridge_publishes_step() == step);
}

typedef struct {
    const char *cut;
    uint32_t seconds;
} cut_limit_t;

static void end_late(void *arg)
{
    const cut_limit_t *limit = arg;
    uint32_t seed;

    do {
        seed = begun;
        host_wait_seconds(limit->seconds);
    } while (seed != begun);
    printf("a seed of the run with the cut %s passed %u seconds\n",
        limit->cut, limit->seconds);
    fflush(stdout);
    _Exit(CUT_LATE);
}

/*
** Ends the program if a seed runs for more than its seconds. So a cut that makes
** a run hang ends only its own run, and the run of all cuts names it. A run with
** the cut none has the limit of its case only. With --late as the last word the
** limit is 0, and the program waits for its end.
*/
static void start_limit(const char *cut, bool late)
{
    static cut_limit_t limit;
    static host_thread_t thread;

    if (!late && !strcmp(cut, "none"))
        return;
    limit = (cut_limit_t){ cut, late ? 0 : CUT_SECONDS };
    thread = (host_thread_t){ end_late, &limit, nullptr };
    host_thread_start(&thread);
    if (late)
        host_thread_join(&thread);
}

/*
** Selects the cut of the test build of Bridge, and gives -1 so the run goes on.
** Refuses a name that is no cut with CUT_CRASHED.
*/
int cut_pick(int count, char **words, const char *cut)
{
    if (bridge_cut_select(cut)) {
        printf("the test build of Bridge has no cut '%s'\n", cut);
        return (CUT_CRASHED);
    }
    printf("cut: %s\n", bridge_cut_name());
    start_limit(cut, count && !strcmp(words[count - 1], "--late"));
    return (-1);
}
