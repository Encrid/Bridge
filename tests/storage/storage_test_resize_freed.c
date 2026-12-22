/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "storage_inside.h"
#include "storage_list.h"
#include "storage_test.h"

enum storage_test_end storage_test_resize_freed(storage_test_t *t)
{
    storage_t *r = t->w->storage;
    uint64_t id;
    uint64_t next;
    uint32_t index;

    if (storage_reserve(r, 0, &id, 1) != 1)
        return (STORAGE_TEST_FAILED);
    index = (uint32_t)id;
    storage_release(r, &id, 1);
    next = (uint64_t)r->index[index].generation << 32 | index;
    printf("the next generation of a freed index, whose table is %s: "
        "found no slot: %s\n", r->index[index].table == DEAD ? "DEAD"
        : "another", storage_resize_gone(r, next, BRIDGE_TABLE) ? "yes"
        : "no");
    return (STORAGE_TEST_DONE);
}
