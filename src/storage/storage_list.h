/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_LIST_H
    #define BRIDGE_SRC_STORAGE_LIST_H

    #include <string.h>

    #include "bridge_cut.h"
    #include "storage_inside.h"
    #include "storage_page.h"

constexpr uint32_t ITEMS = sizeof(bridge_items_t);
constexpr uint32_t MESSAGE_HEAD = 8;

typedef struct {
    storage_t *r;
    uint32_t value;
    heap_owner_t who;
} list_at_t;

typedef struct {
    uint32_t at;
    uint32_t count;
    uint32_t room;
} list_head_t;

static inline bridge_list_cell_t *get_list_cell(const storage_t *r,
    const storage_type_t *type, uint64_t id, uint32_t k)
{
    uint64_t at = (uint64_t)(uint32_t)id * type->list_count + k;
    const bridge_list_record_t *record = (const void *)(r->w->shared
        + type->list_record);

    return ((bridge_list_cell_t *)(void *)(r->w->shared + record->cells)
        + at);
}

static inline bridge_list_cell_t cell_of(const storage_list_t *l,
    uint32_t block, uint32_t room)
{
    return ((bridge_list_cell_t){ block, block ? room : l->room });
}

static inline list_head_t read_head(const list_at_t *at,
    const storage_list_t *l)
{
    const storage_type_t *type = at->r->types[at->who.type];
    const bridge_list_cell_t *cell = get_list_cell(at->r, type, at->who.owner,
        (uint32_t)(l - type->lists));
    list_head_t head = { cell->at, 0, cell->room };

    memcpy(&head.count, at->r->w->shared + at->value + l->at + 4, 4);
    if (!BRIDGE_CUT(list_count_most))
        head.count = head.count < head.room ? head.count : head.room;
    return (head);
}

static inline void write_head(const list_at_t *at, const storage_list_t *l,
    list_head_t head)
{
    const storage_type_t *type = at->r->types[at->who.type];
    bridge_items_t row = { 0, head.count };

    memcpy(at->r->w->shared + at->value + l->at, &row, sizeof(row));
    stamp_cells(at->r, type->id, 1);
    *get_list_cell(at->r, type, at->who.owner, (uint32_t)(l - type->lists))
        = cell_of(l, head.at, head.room);
}

static inline heap_owner_t owner_of(uint64_t id, const storage_type_t *type)
{
    return ((heap_owner_t){ id, type->id });
}

void storage_clear_rest(const list_at_t *at, uint32_t block, uint32_t used,
    uint32_t len);

uint32_t storage_place_items(const list_at_t *at, const storage_list_t *l,
    const uint8_t *from, uint32_t count);

[[nodiscard]] uint32_t storage_put_lists(const list_at_t *at,
    const storage_type_t *type, const uint8_t *queued);

void storage_doom_lists(storage_t *r, uint64_t id,
    const storage_type_t *type);

void storage_carry_cells(storage_t *r, const storage_move_t *move,
    uint32_t index);

void storage_carry_blocks(storage_t *r, const storage_move_t *move);

void storage_doom_gone(storage_t *r, uint32_t index, const uint64_t *before,
    const uint64_t *after);

void storage_doom_changed(storage_t *r);

void storage_doom_type(storage_t *r, const storage_type_t *type);

[[nodiscard]] uint32_t storage_put_value(storage_t *r, const change_t *ch,
    const uint8_t *value, uint32_t to);

[[nodiscard]] uint32_t storage_copy_lists(storage_t *r, uint64_t from,
    uint32_t to, const storage_type_t *type);

[[nodiscard]] uint32_t storage_send(storage_t *r, const change_t *ch,
    const uint8_t *value);
void storage_drop_messages(storage_t *r, const storage_type_t *type);
[[nodiscard]] uint32_t storage_resize(storage_t *r, const change_t *ch,
    const uint8_t *asked);
bool storage_resize_gone(const storage_t *r, uint64_t id,
    enum bridge_storage kept);

#endif
