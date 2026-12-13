/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "storage_test.h"

static void say_bytes(const bridge_world_t *w, uint32_t at)
{
    uint32_t v[2];

    memcpy(v, w->shared + at, sizeof(v));
    printf("bytes %u to %u: %u %u\n", at, at + 7u, v[0], v[1]);
}

bool storage_test_script_kept(storage_test_t *t, const char *step)
{
    if (!strcmp(step, "keep")) {
        t->w->table_keep = 8;
        printf("keep: %u\n", t->w->table_keep);
    } else if (!strcmp(step, "reserved"))
        say_bytes(t->w, 0);
    else if (!strcmp(step, "directory"))
        say_bytes(t->w, t->w->directory);
    else
        return (false);
    return (true);
}
