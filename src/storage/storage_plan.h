/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef STORAGE_PLAN_H
    #define STORAGE_PLAN_H

    #include "storage_inside.h"

constexpr uint32_t STORAGE_PARTS = 7;

typedef struct {
    void **at;
    size_t len;
} storage_part_t;

typedef struct {
    storage_t was;
    region_t space;
    uint8_t *room;
} storage_plan_t;

[[nodiscard]] uint64_t storage_size_plan(const storage_t *r);

void storage_open_plan(storage_t *r, storage_plan_t *p);

void storage_close_plan(storage_t *r, const storage_plan_t *p);

#endif
