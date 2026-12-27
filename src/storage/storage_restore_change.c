/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage.h"
#include "storage_read.h"

static declared_type_t *find_declared(const module_t *k, uint32_t id,
    bool *may)
{
    const bool cut = BRIDGE_CUT(change_worker);
    const module_t *m = ((k->main != nullptr) & !cut) ? k->main : k;

    for (uint32_t i = 0; i < m->declared_count - m->found_count; i++) {
        if (m->declared[i]->type->id == id) {
            *may = m->may_write[i];
            return (m->declared[i]);
        }
    }
    return (nullptr);
}

static bool is_change_fit(const change_t *ch, bool may)
{
    const declared_type_t *c = ch->c;

    if (ch->op == CHANGE_DESTROY)
        return (!ch->size);
    if (ch->op == CHANGE_CLONE)
        return (ch->size && ch->size % 16u == 0);
    if (!c)
        return (false);
    if (ch->op == CHANGE_SEND || c->storage == BRIDGE_MESSAGE)
        return (ch->op == CHANGE_SEND && c->storage == BRIDGE_MESSAGE
            && !ch->id && ch->size == c->size);
    if (!may || !ch->id != (c->storage == BRIDGE_SINGLETON))
        return (false);
    if (ch->op == CHANGE_ATTACH && c->list_count)
        return (ch->size >= ((c->size + 7u) & ~7u));
    if (ch->op == CHANGE_ATTACH)
        return (ch->size == c->size);
    if (ch->op == CHANGE_DETACH)
        return (!ch->size);
    return (ch->op == CHANGE_RESIZE && ch->size == 8u);
}

static void put_change(uint8_t *to, const change_t *ch,
    const uint8_t *payload)
{
    if (!to)
        return;
    memcpy(to, ch, sizeof(*ch));
    memcpy(to + sizeof(*ch), payload, ch->size);
}

uint32_t storage_restore_change(const storage_t *r, module_t *m,
    image_in_t *in, uint32_t at)
{
    change_t ch = { .id = image_u64(in) };
    uint32_t type = image_u32(in);
    bool may = false;
    const uint8_t *payload;

    image_pad(in, 4);
    ch.size = image_u32(in);
    ch.op = (enum change_op)image_u32(in);
    ch.c = type == UINT32_MAX ? nullptr : find_declared(m, type, &may);
    if (!image_check(in, (type == UINT32_MAX || ch.c) && (uint64_t)at
        + BRIDGE_CHANGE_HEAD + ((ch.size + 7ull) & ~7ull) <= in->last
        && is_change_fit(&ch, may), "a queued change breaks a rule of its op"))
        return (0);
    payload = image_take(in, ch.size);
    image_pad(in, (8u - ch.size % 8u) % 8u);
    if (!payload || !image_check(in, storage_check_payload(r, &ch, payload,
        in->high), "a queued change holds a value outside its rules"))
        return (0);
    put_change(in->write ? m->queue + at : nullptr, &ch, payload);
    return (BRIDGE_CHANGE_BYTES(ch.size));
}

void storage_restore_ids(storage_t *r, image_in_t *in, module_t *m,
    const uint64_t *v)
{
    uint64_t id;

    for (uint32_t i = 0; i < (uint32_t)v[4] && !in->why; i++) {
        id = image_u64(in);
        if (image_check(in, (uint32_t)id && (uint32_t)id < r->w->entities,
            "a spawn block holds an id outside the entities") && in->write)
            m->ids[i] = id;
    }
    if (!in->write)
        return;
    m->id_count = (uint32_t)v[4];
    m->id_next = (uint32_t)v[5];
    m->ids_log = (ids_log_t){ .tick = r->w->ticks };
}
