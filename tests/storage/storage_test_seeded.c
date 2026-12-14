/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage.h"
#include "storage_inside.h"
#include "storage_test.h"

static const char *const NAMES[9] = { "s:far", "s:first", "s:dup",
    "s:setfar", "s:set", "s:setheld", "s:dirfar", "s:dir", "s:dirheld" };

static const uint32_t SEATS[9][2] = { { 200, 0 }, { 40, 0 }, { 40, 0 },
    { 41, 9 }, { 42, 1 }, { 43, 1 }, { 44, 9 }, { 45, 1 }, { 46, 1 } };

static const enum bridge_storage KINDS[9] = { BRIDGE_TABLE, BRIDGE_TABLE,
    BRIDGE_TABLE, BRIDGE_SPARSE_SET, BRIDGE_SPARSE_SET, BRIDGE_SPARSE_SET,
    BRIDGE_DIRECT_INDEXED, BRIDGE_DIRECT_INDEXED, BRIDGE_DIRECT_INDEXED };

static void plant(storage_t *r)
{
    r->seeds = calloc(9, sizeof(*r->seeds));
    if (!r->seeds)
        return;
    for (uint32_t i = 0; i < 9; i++)
        r->seeds[i] = (storage_seed_t){ (const uint8_t *)NAMES[i],
            (uint32_t)strlen(NAMES[i]), SEATS[i][0], SEATS[i][1], 0 };
    r->seed_count = 9;
}

enum storage_test_end storage_test_seat_seeds(storage_test_t *t)
{
    storage_t *r = t->w->storage;
    storage_shape_t shape = { 4, 4, BRIDGE_TABLE, 0, nullptr };
    storage_type_t *type;

    plant(r);
    for (uint32_t i = 0; i < 9; i++) {
        shape.kept = KINDS[i];
        shape.name = NAMES[i];
        type = storage_declare(r, &shape);
        if (type)
            printf("%s: id %u slot %u\n", NAMES[i], type->id, type->slot);
    }
    shape = (storage_shape_t){ 4, 4, BRIDGE_TABLE, 0, "s:none" };
    type = storage_declare(r, &shape);
    printf("s:none: id %u\n", type ? type->id : 0);
    storage_drop_seeds(r);
    return (STORAGE_TEST_DONE);
}
