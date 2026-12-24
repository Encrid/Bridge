/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "region_rules.h"
#include "rows.h"

static int run(int count, char **words)
{
    assert(words != nullptr);
    if (count > 1 && !strcmp(words[1], "model"))
        region_rules(words + 1, count - 1);
    return (0);
}

int main(void)
{
    return (rows_run(run));
}
