/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "block.h"
#include "storage_inside.h"
#include "storage_keep.h"
#include "storage_test.h"

constexpr uint32_t FILLS = 4096;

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

/* Takes each free place of the columns. */
static void fill_columns(bridge_world_t *w, uint8_t **at, uint32_t *len)
{
    uint32_t n = 0;

    for (uint32_t size = 1u << 30; size >= 16u; size /= 2u) {
        while (n < FILLS && (at[n] = block_column_regrow(w, nullptr, 0,
            size))) {
            len[n] = size;
            n++;
        }
    }
}

static void free_columns(bridge_world_t *w, uint8_t *const *at,
    const uint32_t *len)
{
    for (uint32_t i = 0; i < FILLS && at[i]; i++)
        block_column_free(w, at[i], len[i]);
}

/*
** A sparse set with an empty table gets a member, and the columns have no
** room for its row. The table stays a kept one, and the world takes its own
** image.
*/
enum storage_test_end storage_test_keep_set_full(storage_test_t *t)
{
    static uint8_t *at[FILLS];
    static uint32_t len[FILLS];
    bridge_artifact_t a = storage_test_state(SPARSE_PATH, 8, 1 << 20, 4096);
    const table_t *tab;
    int64_t size = 0;
    uint8_t *image;

    a.cfg.max_system_failures = 8;
    t->cfg.table_keep = 1000;
    (void)bridge_destroy(t->w);
    t->w = bridge_create(&t->cfg, storage_test_hear, t);
    if (!t->w || storage_test_load(t, &a))
        return (STORAGE_TEST_FAILED);
    storage_test_run_all(t, (const char *const[]){ "spawn", "attach_b",
        "detach_b", nullptr });
    tab = &t->w->storage->tables[t->w->storage->set_table[0]];
    printf("the set table before: %u rows, kept %d\n", tab->rows, tab->kept);
    memset(at, 0, sizeof(at));
    fill_columns(t->w, at, len);
    storage_test_run(t, "attach_b");
    free_columns(t->w, at, len);
    printf("the set table after: %u rows, kept %d\n", tab->rows, tab->kept);
    image = storage_test_take_whole(t->w, &size);
    printf("its own image: %s\n", image && !bridge_apply_image(t->w, image,
        (uint64_t)size) ? "taken" : "refused");
    free(image);
    return (STORAGE_TEST_DONE);
}
