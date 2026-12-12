/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_LIST_H
    #define BRIDGE_SRC_STORAGE_LIST_H

    #include <string.h>

    #include "storage_inside.h"

constexpr uint32_t ITEMS = sizeof(bridge_items_t);
constexpr uint32_t MESSAGE_HEAD = 8;

typedef struct {
    storage_t *r;
    uint32_t value;
    heap_owner_t who;
} list_at_t;

static inline bridge_items_t read_head(const storage_t *r, uint32_t value,
    const storage_list_t *l)
{
    bridge_items_t head;

    memcpy(&head, r->w->shared + value + l->at, sizeof(head));
    return (head);
}

static inline void write_head(storage_t *r, uint32_t value,
    const storage_list_t *l, bridge_items_t head)
{
    memcpy(r->w->shared + value + l->at, &head, sizeof(head));
}

static inline heap_owner_t owner_of(uint64_t id, const storage_type_t *type)
{
    return ((heap_owner_t){ id, type->id });
}

static inline uint64_t id_of(const storage_t *r, uint32_t index)
{
    return ((uint64_t)r->index[index].generation << 32 | index);
}

uint32_t storage_place_items(const list_at_t *at, const storage_list_t *l,
    const uint8_t *from, uint32_t count);

[[nodiscard]] uint32_t storage_put_lists(const list_at_t *at,
    const storage_type_t *type, const uint8_t *queued);

void storage_doom_lists(storage_t *r, uint64_t id,
    const storage_type_t *type, uint32_t value);

void storage_doom_gone(storage_t *r, uint32_t index, const uint64_t *before,
    const uint64_t *after);

void storage_doom_changed(storage_t *r);

[[nodiscard]] uint32_t storage_put_value(storage_t *r, const change_t *ch,
    const uint8_t *value, uint32_t to);

[[nodiscard]] uint32_t storage_copy_lists(storage_t *r, uint64_t from,
    uint32_t to, const storage_type_t *type);

[[nodiscard]] uint32_t storage_send(storage_t *r, const change_t *ch,
    const uint8_t *value);
void storage_drop_messages(storage_t *r, const storage_type_t *type);
[[nodiscard]] uint32_t storage_resize(storage_t *r, const change_t *ch,
    const uint8_t *asked);

#endif
