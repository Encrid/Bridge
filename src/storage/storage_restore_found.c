/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi.h"
#include "schedule_share.h"
#include "storage.h"
#include "storage_read.h"

static bool is_free(const module_t *m, const uint8_t *ids, uint32_t i,
    const declared_type_t *c)
{
    uint32_t base = m->declared_count - m->found_count;
    uint32_t id;
    bool free = c && abi_may_hold(m, c, false);

    for (uint32_t k = 0; free && k < base; k++)
        free = m->declared[k] != c;
    for (uint32_t k = 0; free && k < i; k++) {
        memcpy(&id, ids + 4ull * k, 4);
        free = id != c->type->id;
    }
    return (free);
}

static void put_found(const storage_t *r, module_t *m, const uint8_t *ids,
    uint32_t count)
{
    declared_type_t **slot = m->declared + m->declared_count - m->found_count;
    uint32_t id;

    for (uint32_t i = 0; i < m->found_count + m->asked_count; i++) {
        slot[i]->users--;
        storage_end_use(r, m, slot[i]->type);
    }
    m->declared_count += count - m->found_count;
    m->asked_count = 0;
    m->found_count = count;
    for (uint32_t i = m->declared_count - count; i < m->declared_count; i++) {
        memcpy(&id, ids, 4);
        ids += 4;
        m->declared[i] = storage_find_declared(r->w, id);
        m->policy[i] = 0;
        m->may_write[i] = abi_may_hold(m, m->declared[i], true);
        m->declared[i]->users++;
        storage_let_use(r, m, m->declared[i]->type, m->may_write[i]);
    }
}

static bool make_room(storage_t *r, module_t *m, uint32_t count)
{
    uint32_t own = m->found_count + m->asked_count;
    uint32_t base = m->declared_count - m->found_count;

    return (abi_grow_slots(m, (size_t)base + (count > own ? count : own) + 1u)
        && storage_make_writable(r, m));
}

static void read_found(storage_t *r, image_in_t *in, module_t *m)
{
    uint32_t count = image_u32(in);
    const uint8_t *ids = image_take(in, 4ull * count);
    uint32_t id;

    for (uint32_t i = 0; ids && i < count && !in->why; i++) {
        memcpy(&id, ids + 4ull * i, 4);
        (void)image_check(in, is_free(m, ids, i, storage_find_declared(r->w,
            id)), "a module found a type that it cannot find here");
    }
    if (!ids || in->why || !image_check_room(in, make_room(r, m, count),
        "there is no memory for the types that a module found"))
        return;
    if (in->write)
        put_found(r, m, ids, count);
    for (uint32_t i = 0; m->workers && i + 1u < m->split; i++)
        schedule_share_fields(m->workers[i], m);
}

void storage_restore_found(storage_t *r, image_in_t *in)
{
    module_t *m = r->w->modules;

    if (m && !image_check(in, in->pos < in->end, "it does not tell which "
        "types its modules found: another version of Bridge took it"))
        return;
    while (m && !in->why) {
        read_found(r, in, m);
        m = m->next;
    }
}
