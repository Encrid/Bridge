/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_declare.h"
#include "bridge_cut.h"

static bool is_user(const bridge_system_t *s, const declared_type_t *c)
{
    for (uint32_t i = 0; i < s->terms; i++)
        if (s->asked[i].type == c->type)
            return (true);
    for (uint32_t i = 0; i < s->change_count; i++)
        if (s->changes[i] == c)
            return (true);
    return (false);
}

bool abi_declares(const module_t *m, const declared_type_t *c)
{
    uint32_t i = 0;

    while (i < m->declared_count && (m->declared[i] != c || !m->policy[i]))
        i++;
    return (i < m->declared_count);
}

static bool is_queued(const module_t *m, const declared_type_t *c)
{
    bool names = false;
    uint32_t at = 0;
    change_t ch;

    while (at < m->queue_len && !names) {
        memcpy(&ch, m->queue + at, sizeof(ch));
        names = ch.c == c;
        at += BRIDGE_CHANGE_BYTES(ch.size);
    }
    return (names && !BRIDGE_CUT(found_queued));
}

int abi_check_found(const declaring_t *g)
{
    const bridge_world_t *w = g->m->w;
    const bridge_system_t *s;

    for (uint32_t i = 0; i < w->system_count; i++) {
        s = w->systems[i];
        if (s->m == g->m && is_user(s, g->c))
            return (abi_refuse(g->m, "type '%s' is declared another way than "
                "'%s' found it", g->name, s->name));
    }
    if (is_queued(g->m, g->c))
        return (abi_refuse(g->m, "type '%s' is declared another way than a "
            "change of it that is queued", g->name));
    return (0);
}

void abi_take_found(const declaring_t *g, uint32_t i)
{
    module_t *m = g->m;
    storage_t *storage = m->w->storage;

    g->was->users--;
    g->c->users++;
    storage_end_use(storage, m, g->was->type);
    m->declared[i] = g->c;
    storage_let_use(storage, m, g->c->type, m->may_write[i]);
}
