/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "pool_rules.h"
#include "rows.h"

static thread_local bool is_caller;

bool pool_rules_is_caller(void)
{
    return (is_caller);
}

static int run(int count, char **words)
{
    assert(words != nullptr);
    if (count > 1 && !strcmp(words[1], "model"))
        pool_rules(words + 1, count - 1);
    else
        printf("no mode\n");
    return (0);
}

int main(void)
{
    is_caller = true;
    return (rows_run(run));
}
