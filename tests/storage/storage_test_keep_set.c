/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "storage_inside.h"
#include "storage_keep.h"
#include "storage_test.h"

static uint32_t find_archetype(const storage_t *r)
{
    uint32_t t = 1;

    while (t < r->table_high && (!r->tables[t].live || r->tables[t].set))
        t++;
    return (t < r->table_high ? t : 0);
}

enum storage_test_end storage_test_keep_set(storage_test_t *t)
{
    bridge_artifact_t a = storage_test_state(SPARSE_PATH, 8, 1 << 20, 4096);
    storage_t *r;
    uint32_t set;

    t->cfg.table_keep = 1000;
    (void)bridge_destroy(t->w);
    t->w = bridge_create(&t->cfg, storage_test_hear, t);
    if (!t->w || storage_test_load(t, &a))
        return (STORAGE_TEST_FAILED);
    r = t->w->storage;
    storage_test_run(t, "spawn");
    storage_test_run(t, "attach_b");
    set = r->set_table[0];
    storage_test_run(t, "detach_b");
    storage_test_run(t, "destroy");
    printf("the set table %s first, the oldest kept archetype %s\n",
        set && r->tables[set].kept && r->keep_head == set ? "kept" : "not kept",
        find_oldest_kept(r) == find_archetype(r) ? "found" : "missed");
    return (STORAGE_TEST_DONE);
}

enum storage_test_end storage_test_keep_two(storage_test_t *t)
{
    bridge_artifact_t a = storage_test_state(STORE_PATH, 6, 1 << 20, 1 << 20);
    uint32_t first;
    storage_t *r;

    t->cfg.table_keep = 1000;
    (void)bridge_destroy(t->w);
    t->w = bridge_create(&t->cfg, storage_test_hear, t);
    if (!t->w || storage_test_load(t, &a))
        return (STORAGE_TEST_FAILED);
    r = t->w->storage;
    storage_test_run_all(t, (const char *const[]){ "spawn", "attach_a",
        "destroy", "spawn", "attach_b", "destroy", "spawn", "attach_b",
        nullptr });
    first = r->keep_head;
    printf("the later of two kept tables filled again: the first %s, "
        "alone %s\n", first && r->tables[first].kept ? "kept" : "gone",
        first && r->keep_tail == first ? "yes" : "no");
    return (STORAGE_TEST_DONE);
}
