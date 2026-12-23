/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cut.h"

/* The path of this program, kept by main, as a row gives no path. */
const char *cut_self(const char *set)
{
    static const char *self;

    if (set)
        self = set;
    return (self);
}

/* The length of the path p with no .exe at its end. */
static int cut_stem(const char *p)
{
    size_t len = strlen(p);

    return ((int)(len > 4 && !strcmp(p + len - 4, ".exe") ? len - 4 : len));
}

/*
** The build that ships holds no cut. So a run with a cut runs the same words
** in the program <this>-cut next to this one, which links the test build of
** Bridge, and gives its status.
*/
int cut_pick(int count, char **words, const char *cut)
{
    char line[4096];
    const char *self = cut_self(nullptr);
    int stem = cut_stem(self);
    int at = snprintf(line, sizeof(line), "\"%.*s-cut%s\"", stem, self,
        self + stem);

    (void)cut;
    for (int i = 1; i < count && at < (int)sizeof(line); i++)
        at += snprintf(line + at, sizeof(line) - (size_t)at, " %s", words[i]);
    if (at >= (int)sizeof(line)) {
        printf("cut: the words of the run are too long\n");
        return (1);
    }
    fflush(stdout);
    return (system(line) ? 1 : 0);
}
