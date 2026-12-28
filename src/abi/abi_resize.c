/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_entry.h"

static const storage_list_t *find_list(const declared_type_t *c,
    uint32_t field)
{
    for (uint32_t k = 0; k < c->list_count; k++) {
        if (c->lists[k].at == field)
            return (&c->lists[k]);
    }
    return (nullptr);
}

static int check_resize(module_t *m, const declared_type_t *c,
    const bridge_resize_t *z)
{
    const storage_list_t *l = find_list(c, z->field);

    if (check_owner(m, "resize", z->id, c))
        return (1);
    if (!l)
        return (abi_refuse(m, "resize: '%s' has no list at byte %u", c->name,
            z->field));
    if ((uint64_t)z->room * l->item <= m->w->heap_len)
        return (0);
    return (abi_refuse(m, "resize: a room of %u items, for the list at byte "
        "%u of '%s', is more than [budget] heap of %u bytes", z->room,
        z->field, c->name, m->w->heap_len));
}

int abi_resize(void *ud, const uint64_t *a, [[maybe_unused]] uint64_t *r)
{
    module_t *m = ud;
    const void *at = abi_get_stated(m, a[0], sizeof(bridge_resize_t),
        "resize");
    bridge_resize_t z;
    change_t ch = { 0, nullptr, 8, CHANGE_RESIZE };
    uint32_t asked[2];

    if (!at)
        return (1);
    memcpy(&z, at, sizeof(z));
    ch.id = z.id;
    ch.c = abi_check_written(m, z.slot, "resize");
    if (!ch.c || check_resize(m, ch.c, &z))
        return (1);
    asked[0] = z.field;
    asked[1] = z.room;
    return (queue_change(m, &ch, ch.size, asked));
}
