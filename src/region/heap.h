/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_HEAP_H
    #define BRIDGE_SRC_HEAP_H

    #include <stdint.h>

    #include "region.h"

constexpr uint32_t HEAP_STEP = 16;
constexpr uint32_t HEAP_DYING = 1u << 31;

typedef struct {
    uint64_t owner;
    uint32_t type;
} heap_owner_t;

typedef struct {
    uint32_t at;
    uint32_t len;
    uint64_t owner;
    uint32_t type;
    uint32_t pad;
} heap_block_t;

typedef struct {
    region_t space;
    heap_block_t *blocks;
    uint32_t count;
    uint32_t room;
    uint32_t dying;
    uint32_t base;
    uint32_t edits;
} heap_t;

[[nodiscard]] bool heap_make(heap_t *h, uint32_t base, uint32_t len);

void heap_free(heap_t *h);

uint32_t heap_take(heap_t *h, uint32_t len, heap_owner_t who);

uint32_t heap_find(const heap_t *h, uint32_t at);

uint32_t heap_room(const heap_t *h, uint32_t at);

void heap_doom(heap_t *h, uint32_t at);

void heap_settle(heap_t *h);

void heap_give_back(heap_t *h, uint32_t type);

void heap_doom_type(heap_t *h, uint32_t type);

void heap_rekey(heap_t *h, uint32_t from, uint32_t to);

#endif
