/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_SAVED_H
    #define BRIDGE_SRC_STORAGE_SAVED_H

    #include "storage_inside.h"

typedef struct {
    storage_t was;
    region_t space;
    table_t *tables;
    uint32_t *next;
    uint64_t *sets;
    range_t *gaps;
    uint8_t *marks;
    uint8_t *blocks;
    uint64_t blocks_len;
} storage_saved_t;

typedef struct {
    uint32_t t;
    uint32_t len;
} saved_block_t;

[[nodiscard]] bool storage_save_tables(const storage_t *r,
    storage_saved_t *s);

[[nodiscard]] bool storage_save_blocks(const storage_t *r,
    storage_saved_t *s);

[[nodiscard]] bool storage_save_marks(const storage_t *r,
    storage_saved_t *s);

void storage_put_blocks(storage_t *r, const storage_saved_t *s);

void storage_put_marks(const storage_t *r, const storage_saved_t *s);

void storage_put_back(storage_t *r, const storage_saved_t *s);

void storage_forget_saved(storage_saved_t *s);

#endif
