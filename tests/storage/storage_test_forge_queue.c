/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage_inside.h"
#include "storage_test.h"

static uint8_t *find_change(module_t *m, enum change_op op, uint32_t *at)
{
    change_t ch;

    *at = 0;
    while (*at < m->queue_len) {
        memcpy(&ch, m->queue + *at, sizeof(ch));
        if (ch.op == op && ch.size)
            return (m->queue + *at);
        *at += BRIDGE_CHANGE_BYTES(ch.size);
    }
    return (nullptr);
}

static bool forge_mark(module_t *m)
{
    uint32_t at = 0;
    uint32_t k = 1;
    uint32_t count = m->mark_count + 1u;

    if (!find_change(m, CHANGE_ATTACH, &at))
        return (false);
    at += BRIDGE_CHANGE_HEAD;
    while (k < m->mark_count && m->marks[k].at < at)
        k++;
    k -= k > 1u;
    if (k == m->mark_count && count > m->mark_room)
        return (false);
    if (k == m->mark_count) {
        m->marks[k] = m->marks[0];
        storage_test_forge_put(&m->mark_count, &count, 4);
    }
    storage_test_forge_put(&m->marks[k].at, &at, 4);
    return (true);
}

static bool forge_change(module_t *m, const char *what)
{
    static const uint64_t ZERO = 0;
    uint32_t at = 0;
    uint8_t *ch = find_change(m, CHANGE_ATTACH, &at);
    uint32_t i = 0;

    if (!strcmp(what, "owner") && ch)
        storage_test_forge_put(ch, &ZERO, 8);
    if (!strcmp(what, "owner"))
        return (ch != nullptr);
    ch = find_change(m, CHANGE_SEND, &at);
    while (ch && i < m->declared_count
        && (m->declared[i]->storage != BRIDGE_TABLE
        || m->declared[i]->size != ((const change_t *)(void *)ch)->size))
        i++;
    if (!ch || i == m->declared_count)
        return (false);
    storage_test_forge_put(ch + 8, &m->declared[i], sizeof(void *));
    return (true);
}

static bool forge_ids(module_t *m, const char *what)
{
    uint32_t at = 0;
    uint8_t *ch = find_change(m, CHANGE_CLONE, &at);
    uint64_t id = m->ids[0];

    if (!strcmp(what, "made") && ch && m->id_next < m->id_count)
        storage_test_forge_put(ch + BRIDGE_CHANGE_HEAD + 8u,
            &m->ids[m->id_next], 8);
    if (!strcmp(what, "remade") && ch)
        storage_test_forge_put(ch + BRIDGE_CHANGE_HEAD + 24u,
            ch + BRIDGE_CHANGE_HEAD + 8u, 8);
    if (!strcmp(what, "made") || !strcmp(what, "remade"))
        return (ch && (what[0] == 'r' || m->id_next < m->id_count));
    if (m->id_count < 2u)
        return (false);
    if (!strcmp(what, "held"))
        id = (id >> 32 << 32) | 1u;
    storage_test_forge_put(&m->ids[1], &id, 8);
    return (true);
}

bool storage_test_forge_queue(storage_t *r, const char *what)
{
    module_t *m = r->w->modules;

    while (m && strcmp(m->identity, "queued:queued@0.1.0"))
        m = m->next;
    if (!m)
        return (false);
    if (!strcmp(what, "mark"))
        return (forge_mark(m));
    if (!strcmp(what, "owner") || !strcmp(what, "send"))
        return (forge_change(m, what));
    if (!strcmp(what, "held") || !strcmp(what, "twice")
        || !strcmp(what, "made") || !strcmp(what, "remade")
        || !strcmp(what, "back"))
        return (forge_ids(m, what));
    return (false);
}
