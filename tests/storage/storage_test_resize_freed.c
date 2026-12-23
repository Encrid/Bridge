/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "storage_inside.h"
#include "storage_list.h"
#include "storage_test.h"

/*
** A resize of that id goes through storage_resize only when the check says
** gone: a cut check lets the id through, and the read of a freed index is not
** a claim.
*/
static void resize_gone(storage_t *r, uint64_t id)
{
    storage_list_t list = { .item = 4, .room = 1 };
    storage_type_t type = { .kept = BRIDGE_TABLE, .lists = &list,
        .list_count = 1 };
    declared_type_t c = { .type = &type };
    change_t ch = { id, &c, 8, CHANGE_RESIZE };
    uint32_t asked[2] = { 0, 6 };
    uint32_t was[2] = { r->item_stamps[0], r->item_stamps[r->type_room] };
    uint32_t gave;

    r->w->ticks += 7;
    gave = storage_resize(r, &ch, (const uint8_t *)asked);
    printf("storage_resize of it gives %u, and the item stamps moved: %s\n",
        gave, was[0] != r->item_stamps[0]
        || was[1] != r->item_stamps[r->type_room] ? "yes" : "no");
}

enum storage_test_end storage_test_resize_freed(storage_test_t *t)
{
    storage_t *r = t->w->storage;
    uint64_t id;
    uint64_t next;
    uint32_t index;
    bool gone;

    if (storage_reserve(r, 0, &id, 1) != 1 || !r->item_stamps)
        return (STORAGE_TEST_FAILED);
    index = (uint32_t)id;
    storage_release(r, &id, 1);
    next = (uint64_t)r->index[index].generation << 32 | index;
    gone = storage_resize_gone(r, next, BRIDGE_TABLE);
    printf("the next generation of a freed index, whose table is %s: "
        "found no slot: %s\n", r->index[index].table == DEAD ? "DEAD"
        : "another", gone ? "yes" : "no");
    if (gone)
        resize_gone(r, next);
    return (STORAGE_TEST_DONE);
}
