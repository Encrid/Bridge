/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_cut_test.h"
#include "cut.h"

/* Keeps the path of the program that links the test build, or gives it. */
const char *cut_build(const char *set)
{
    static const char *path = "";

    if (set)
        path = set;
    return (path);
}

void cut_begin(void)
{
}

uint64_t cut_work(void)
{
    return (0);
}

void cut_close(bool closed)
{
    (void)closed;
}

uint32_t cut_taken(void)
{
    return (0);
}

int64_t cut_held(void)
{
    return (0);
}

int64_t cut_heap(void)
{
    return (0);
}

int32_t cut_lent(void)
{
    return (0);
}

bool cut_limit(uint64_t most)
{
    (void)most;
    return (false);
}

uint64_t cut_refused(void)
{
    return (0);
}

bool cut_hollow(bool hollow)
{
    (void)hollow;
    return (false);
}

bool cut_can(void)
{
    return (false);
}

/* Sets how far a barrier moves the tick. Gives whether this build can. */
bool cut_ticks(uint32_t step)
{
    (void)step;
    return (false);
}

/* Sets how far a publish moves the count of a module, as cut_ticks. */
bool cut_publishes(uint32_t step)
{
    (void)step;
    return (false);
}

/*
** Runs the line, and gives 1 if the program found a fault. system gives the
** exit code itself on Windows, and 256 times it on POSIX. Each other status
** is a crash, a run of no rule or a run that reached less than it says, and
** gives CUT_CRASHED. A run with --late must end by its limit: CUT_LATE.
*/
static int run_line(const char *line, const char *cut, bool late)
{
    int status;

    fflush(stdout);
    status = system(line);
    if (!status)
        return (0);
    if (status == 1 || status == 256)
        return (1);
    if (late && (status == CUT_LATE || status == 256 * CUT_LATE))
        return (CUT_LATE);
    printf("the program of the cut %s ended with %d\n", cut, status);
    return (CUT_CRASHED);
}

/*
** The build that ships holds no cut. So a run with a cut runs the same words
** in the program of --build, which links the test build of Bridge, and gives
** its status. The shell of Windows gives 1 for a program that is not there, as
** a run that finds a fault does. So it looks for the program first.
*/
int cut_pick(int count, char **words, const char *cut)
{
    const char *path = cut_build(nullptr);
    char line[4096];
    FILE *f = fopen(path, "rb");
    int at = snprintf(line, sizeof(line), "\"%s\"", path);

    if (!f) {
        printf("Assertion failed: there is no program '%s'\n", path);
        return (CUT_CRASHED);
    }
    (void)fclose(f);
    for (int i = 1; i < count && at < (int)sizeof(line); i++)
        at += snprintf(line + at, sizeof(line) - (size_t)at, " %s", words[i]);
    if (at < (int)sizeof(line))
        return (run_line(line, cut, !strcmp(words[count - 1], "--late")));
    printf("cut: the words of the run are too long\n");
    return (CUT_CRASHED);
}
