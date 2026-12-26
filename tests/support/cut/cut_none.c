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

#define CUT_NAME(program) #program
#define CUT_TEXT(program) CUT_NAME(program)

/* The path of this program, kept by main, as a row gives no path. */
const char *cut_self(const char *set)
{
    static const char *self;

    if (set)
        self = set;
    return (self);
}

uint64_t cut_work(void)
{
    return (0);
}

/* Sets how far a barrier moves the tick. Gives whether this build can. */
bool cut_ticks(uint32_t step)
{
    (void)step;
    return (false);
}

/*
** Runs the line, and gives 1 if the program found a fault. system gives the
** exit code itself on Windows, and 256 times it on POSIX. Each other status
** is a crash, or a run of no rule, and gives CUT_CRASHED. It says a line that
** [test] refusal of project.toml names, so that no false row can fail by it.
** A run with --late must end by its limit, and gives CUT_LATE.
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
    printf("Assertion failed: the program of the cut %s ended with %d\n",
        cut, status);
    return (CUT_CRASHED);
}

/*
** The build that ships holds no cut. So a run with a cut runs the same words
** in the program TEST_CUT_PROGRAM of the folder of this one, which links the
** test build of Bridge, and gives its status. Its artifact names the program
** in a define, so test.py builds both programs for a case of this one. The
** shell of Windows gives 1 for a program that is not there, as a run that finds
** a fault does. So it looks for the program first.
*/
int cut_pick(int count, char **words, const char *cut)
{
    char line[4096];
    const char *self = cut_self(nullptr);
    size_t folder = strlen(self);
    char path[1024];
    FILE *f;
    int at;

    while (folder && !strchr("/\\", self[folder - 1]))
        folder--;
    at = snprintf(line, sizeof(line), "\"%.*s%s\"", (int)folder, self,
        &CUT_TEXT(TEST_CUT_PROGRAM)[1]);

    for (int i = 1; i < count && at < (int)sizeof(line); i++)
        at += snprintf(line + at, sizeof(line) - (size_t)at, " %s", words[i]);
    if (at >= (int)sizeof(line)) {
        printf("cut: the words of the run are too long\n");
        return (CUT_CRASHED);
    }
    snprintf(path, sizeof(path), "%.*s%s", (int)folder, self,
        &CUT_TEXT(TEST_CUT_PROGRAM)[1]);
    f = fopen(path, "rb");
    if (!f) {
        printf("Assertion failed: there is no program %s\n", path);
        return (CUT_CRASHED);
    }
    (void)fclose(f);
    return (run_line(line, cut, !strcmp(words[count - 1], "--late")));
}
