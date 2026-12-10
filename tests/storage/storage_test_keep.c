/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "storage_inside.h"
#include "storage_test.h"

static int fill_and_empty(storage_test_t *t, uint32_t *table)
{
    bridge_artifact_t a = storage_test_state(STORE_PATH, 6, 1 << 20, 1 << 20);

    t->cfg.table_keep = (uint32_t)strtoul(t->more, nullptr, 10);
    (void)bridge_destroy(t->w);
    t->w = bridge_create(&t->cfg, storage_test_hear, t);
    if (!t->w || storage_test_load(t, &a))
        return (1);
    storage_test_run(t, "spawn");
    storage_test_run(t, "attach_a");
    *table = storage_test_find_table(t->w);
    storage_test_run(t, "destroy");
    return (*table == 0 || t->w->storage->tables[*table].rows != 0);
}

static const char *name_state(const table_t *tab)
{
    if (!tab->live)
        return ("freed");
    return (tab->kept ? "kept" : "live");
}

enum storage_test_end storage_test_keep_tables(storage_test_t *t)
{
    const char *seen[5] = {};
    uint32_t table = 0;

    if (fill_and_empty(t, &table))
        return (STORAGE_TEST_FAILED);
    for (uint32_t i = 0; i < 4; i++) {
        seen[i] = name_state(&t->w->storage->tables[table]);
        storage_test_run(t, "never");
    }
    storage_test_run(t, "spawn");
    storage_test_run(t, "attach_a");
    seen[4] = name_state(&t->w->storage->tables[table]);
    printf("table_keep %s: %s %s %s %s, filled again %s\n", t->more,
        seen[0], seen[1], seen[2], seen[3], seen[4]);
    return (STORAGE_TEST_DONE);
}

enum storage_test_end storage_test_keep_full(storage_test_t *t)
{
    uint32_t table = 0;

    if (fill_and_empty(t, &table))
        return (STORAGE_TEST_FAILED);
    storage_test_run(t, "spawn");
    storage_test_run(t, "attach_b");
    printf("the new one %s, in the id of the old one: %s\n",
        storage_test_find_table(t->w) ? "made" : "refused",
        storage_test_find_table(t->w) == table ? "yes" : "no");
    return (STORAGE_TEST_DONE);
}

enum storage_test_end storage_test_keep_unload(storage_test_t *t)
{
    uint32_t table = 0;
    const char *before;

    if (fill_and_empty(t, &table))
        return (STORAGE_TEST_FAILED);
    before = name_state(&t->w->storage->tables[table]);
    (void)bridge_unload(t->w, "st:store@0.1.0");
    printf("before the unload %s, after it %s\n", before,
        name_state(&t->w->storage->tables[table]));
    return (STORAGE_TEST_DONE);
}
