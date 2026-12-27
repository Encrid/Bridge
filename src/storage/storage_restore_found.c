/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi.h"
#include "bridge_cut.h"
#include "schedule_share.h"
#include "storage.h"
#include "storage_read.h"

static const declared_type_t *find_free(const storage_t *r,
    const module_t *m, const uint8_t *ids, uint32_t i)
{
    uint32_t base = m->declared_count - m->found_count;
    const declared_type_t *c;
    uint32_t id;

    memcpy(&id, ids + 4ull * i, 4);
    c = storage_find_declared(r->w, id);
    if (c && !abi_may_hold(m, c, false))
        c = nullptr;
    for (uint32_t k = 0; c && k < base; k++)
        if (m->declared[k] == c)
            c = nullptr;
    for (uint32_t k = 0; c && k < i; k++)
        if (!memcmp(ids + 4ull * k, &id, 4) && !BRIDGE_CUT(found_twice))
            c = nullptr;
    return (c);
}

static void drop_found(const storage_t *r, module_t *m)
{
    uint32_t end = m->declared_count + m->asked_count;

    for (uint32_t i = m->declared_count - m->found_count; i < end; i++) {
        m->declared[i]->users--;
        if (i < m->declared_count)
            storage_end_use(r, m, m->declared[i]->type);
    }
    m->declared_count -= m->found_count;
}

static void put_found(const storage_t *r, module_t *m, const found_t *f)
{
    uint32_t end;
    uint32_t id;

    drop_found(r, m);
    end = m->declared_count + f->found + f->asked;
    for (uint32_t i = m->declared_count; i < end; i++) {
        memcpy(&id, f->ids + 4ull * (i - m->declared_count), 4);
        m->declared[i] = storage_find_declared(r->w, id);
        m->policy[i] = 0;
        m->may_write[i] = abi_may_hold(m, m->declared[i], true);
        m->declared[i]->users++;
        if (i < end - f->asked)
            storage_let_use(r, m, m->declared[i]->type, m->may_write[i]);
    }
    m->declared_count += f->found;
    m->found_count = f->found;
    m->asked_count = f->asked;
}

static void read_found(storage_t *r, image_in_t *in, module_t *m)
{
    uint32_t most = m->found_count + m->asked_count;
    found_t f = { .found = image_u32(in) };
    uint64_t all;

    f.asked = image_u32(in);
    f.ids = image_take(in, 4ull * f.found + 4ull * f.asked);
    all = (uint64_t)f.found + f.asked;
    for (uint32_t i = 0; f.ids && !in->why && i < all; i++)
        (void)image_check(in, find_free(r, m, f.ids, i) != nullptr,
            "a module found a type that it cannot find here");
    if (in->why)
        return;
    if (in->write)
        put_found(r, m, &f);
    else
        (void)image_check_room(in, abi_grow_slots(m, m->declared_count
            - m->found_count + (all > most ? all : most) + 1u)
            && storage_make_writable(r, m), "there is no memory for the "
            "types that a module found");
}

void storage_restore_found(storage_t *r, image_in_t *in)
{
    module_t *m = r->w->modules;

    if (m && !image_check(in, in->pos < in->end, "it does not tell which "
        "types its modules found: another version of Bridge took it"))
        return;
    while (m && !in->why) {
        read_found(r, in, m);
        for (uint32_t i = 0; m->workers && i + 1u < m->split; i++)
            schedule_share_fields(m->workers[i], m);
        m = m->next;
    }
}
