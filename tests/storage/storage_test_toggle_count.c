/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "storage_reach.h"
#include "storage_test.h"

static void say_count(storage_test_t *t, const char *when)
{
    storage_t *r = t->w->storage;
    const storage_type_t *type = storage_test_find_type(t->w, "st:T");
    uint32_t table = storage_test_find_table(t->w);
    uint32_t column = type && table ? get_columns(r, table)[type->id] : 0;
    uint32_t on = 0;

    if (column)
        memcpy(&on, t->w->shared + column - 12, 4);
    printf("%s: %u of %u on\n", when, on, table ? r->tables[table].rows : 0);
}

enum storage_test_end storage_test_count_toggle(storage_test_t *t)
{
    bridge_artifact_t a = storage_test_state(TOGGLE_PATH, 16, 1 << 20, 4096);

    if (storage_test_try_load(t, &a))
        return (STORAGE_TEST_FAILED);
    storage_test_run(t, "spawn");
    say_count(t, "after spawn");
    if (t->more && !strcmp(t->more, "lone")) {
        storage_test_run(t, "far");
        storage_test_run(t, "near");
        say_count(t, "after an optional write over a table with no T");
    }
    if (!t->more || strcmp(t->more, "unwritten"))
        storage_test_run(t, "flicker");
    say_count(t, "after flicker");
    return (STORAGE_TEST_DONE);
}
