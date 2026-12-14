/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage.h"
#include "storage_list.h"
#include "storage_view.h"
#include "storage_test.h"

static bool forge_cell(storage_t *r, const char *what)
{
    const storage_type_t *bag = storage_test_find_type(r->w, "queued:Bag");
    const heap_t *h = &r->w->heap;
    bridge_list_cell_t cell = { 0, 1 };
    uint32_t i = 0;
    uint32_t e = 0;

    while (bag && i < h->count && h->blocks[i].type != bag->id)
        i++;
    if (!bag || i == h->count)
        return (false);
    if (strcmp(what, "empty")) {
        e = (uint32_t)h->blocks[i].owner;
        cell = *get_list_cell(r, bag, e, 0);
    }
    if (!strcmp(what, "cell"))
        cell.at += 16u;
    if (!strcmp(what, "room"))
        cell.room = h->blocks[i].len / bag->lists[0].item + 1u;
    storage_test_forge_put(get_list_cell(r, bag, e, !strcmp(what, "share")),
        &cell, 8);
    return (true);
}

static bool forge_index(storage_t *r)
{
    const storage_type_t *few = storage_test_find_type(r->w, "queued:Few");
    const table_t *tab = few ? &r->tables[r->set_table[few->slot]] : nullptr;
    uint32_t e;
    uint32_t place[2] = { few ? r->set_table[few->slot] : 0, 0 };

    if (!tab || !tab->rows)
        return (false);
    e = (uint32_t)get_who(r, tab)[0];
    storage_test_forge_put(&r->index[e], place, 8);
    return (true);
}

static bool forge_other(storage_t *r, const char *what)
{
    storage_type_t *mark = storage_test_find_type(r->w, "queued:Mark");
    const uint32_t far = 50;
    uint32_t low = !strcmp(what, "low") ? 2u : 6u;

    if (!strcmp(what, "seed") && mark)
        storage_test_forge_put(&mark->id, &far, 4);
    if (!strcmp(what, "seed"))
        return (mark != nullptr);
    if (!r->w->range_count)
        return (false);
    storage_test_forge_put(&r->w->ranges[0].low, &low, 4);
    return (true);
}

bool storage_test_forge_world(storage_t *r, const char *what)
{
    if (!strcmp(what, "cell") || !strcmp(what, "room")
        || !strcmp(what, "empty") || !strcmp(what, "share"))
        return (forge_cell(r, what));
    if (!strcmp(what, "index"))
        return (forge_index(r));
    if (!strcmp(what, "low") || !strcmp(what, "high")
        || !strcmp(what, "seed"))
        return (forge_other(r, what));
    return (false);
}
