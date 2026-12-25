/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "cut.h"
#include "bridge_cut_test.h"

const char *cut_self(const char *set)
{
    return (set);
}

uint64_t cut_work(void)
{
    return (bridge_work_done());
}

/* Sets how far a barrier moves the tick. Gives whether this build can. */
bool cut_ticks(uint32_t step)
{
    bridge_ticks_set(step);
    return (true);
}

/*
** Selects the cut of the test build of Bridge, and gives -1 so the run goes on.
** Refuses a name that is no cut with 1.
*/
int cut_pick(int count, char **words, const char *cut)
{
    (void)count;
    (void)words;
    if (bridge_cut_select(cut)) {
        printf("no cut '%s': the test build of Bridge has no cut of that "
            "name\n", cut);
        return (1);
    }
    printf("cut: %s\n", bridge_cut_name());
    return (-1);
}
