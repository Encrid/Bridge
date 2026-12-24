/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage_inside.h"
#include "storage_test.h"

static bridge_artifact_t fill_one(storage_test_t *t, uint32_t *table)
{
    bridge_artifact_t a = storage_test_state(STORE_PATH, 6, 1 << 20, 1 << 20);

    t->cfg.table_keep = (uint32_t)strtoul(t->more, nullptr, 10);
    (void)bridge_destroy(t->w);
    t->w = bridge_create(&t->cfg, storage_test_hear, t);
    storage_test_load_reloadable(t->w, &a);
    storage_test_run(t, "spawn");
    storage_test_run(t, "attach_a");
    *table = storage_test_find_table(t->w);
    return (a);
}

static const char *name_kept(const table_t *tab)
{
    if (!tab->live)
        return ("freed");
    return (tab->kept ? "kept" : "live");
}

static uint32_t columns_in_use(const bridge_world_t *w)
{
    const region_t *r = &w->column_space;
    uint32_t in_use = r->used;

    for (uint32_t i = 0; i < r->count; i++)
        in_use -= r->gaps[i].len;
    return (in_use);
}

enum storage_test_end storage_test_keep_block(storage_test_t *t)
{
    uint32_t table = 0;
    uint32_t before;
    uint32_t len;
    const table_t *tab;

    (void)fill_one(t, &table);
    tab = &t->w->storage->tables[table];
    len = tab->block_len;
    before = columns_in_use(t->w);
    storage_test_run(t, "destroy");
    printf("table_keep %s: %s, block of columns given back: %s\n", t->more,
        name_kept(tab), len && !tab->block_len
        && columns_in_use(t->w) + len <= before ? "yes" : "no");
    return (STORAGE_TEST_DONE);
}

enum storage_test_end storage_test_keep_reload(storage_test_t *t)
{
    uint32_t table = 0;
    bridge_artifact_t a = fill_one(t, &table);
    const char *before;

    storage_test_run(t, "destroy");
    before = name_kept(&t->w->storage->tables[table]);
    if (!strcmp(t->what, "keepnoreload"))
        printf("reload: none\n");
    else
        printf("reload: %s\n", bridge_reload(t->w, &a, 1) ? "refused"
            : "done");
    printf("before the reload %s, after it %s\n", before,
        name_kept(&t->w->storage->tables[table]));
    return (STORAGE_TEST_DONE);
}

enum storage_test_end storage_test_keep_walk(storage_test_t *t)
{
    uint32_t table = 0;

    (void)fill_one(t, &table);
    if (strcmp(t->what, "keepfilled"))
        storage_test_run(t, "destroy");
    printf("table_keep %s: %s\n", t->more,
        name_kept(&t->w->storage->tables[table]));
    storage_test_run(t, "look");
    return (STORAGE_TEST_DONE);
}
