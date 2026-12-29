/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_model.h"

static bool is_matched(const model_watcher_t *k, const model_entity_t *x)
{
    bool ok = true;

    for (uint32_t i = 0; i < k->terms; i++)
        ok = ok && (x->has >> k->type[i] & 1) == (k->oper[i] == BRIDGE_AND);
    return (ok);
}

/*
** The events of docs/extern/bridge_abi.h.md, *observe*, for 1 entity that was
** a and is b, with a mask of the types that the barrier attached.
*/
static uint32_t get_events(const model_watcher_t *k, const model_entity_t *a,
    const model_entity_t *b, uint32_t attached)
{
    const bool was = is_matched(k, a);
    const bool is = is_matched(k, b);
    uint32_t events = is && !was ? BRIDGE_ON_ENTER : 0;

    if (was && !is)
        return (BRIDGE_ON_LEAVE & k->events);
    for (uint32_t i = 0; is && i < k->terms; i++)
        if (k->oper[i] == BRIDGE_AND && attached >> k->type[i] & 1)
            events |= BRIDGE_ON_ATTACH;
    return (events & k->events);
}

/* The first bytes of the first value that the record of a trigger has. */
static uint32_t get_removed(const model_t *m, const model_watcher_t *k,
    const model_entity_t *x, uint32_t *mask)
{
    uint32_t value = 0;
    uint32_t sized = 0;

    *mask = 0;
    for (uint32_t i = 0; i < k->terms; i++) {
        *mask |= (x->has >> k->type[i] & 1) << i;
        if (k->oper[i] != BRIDGE_AND || !m->types[k->type[i]].l->size)
            continue;
        if (!sized)
            memcpy(&value, x->v[k->type[i]].bytes, sizeof(value));
        sized++;
    }
    return (value);
}

/* The entity x has a field that clears or cascades, and that names id. */
bool model_names(const model_t *m, const model_entity_t *x, uint32_t k,
    uint64_t id)
{
    const played_layout_t *l = m->types[k].l;
    uint64_t named;
    bool found = false;

    for (uint32_t i = 0; i < 3 && x->has >> k & 1; i++) {
        memcpy(&named, x->v[k].bytes + l->ref_at[i], sizeof(named));
        found = found || (l->ref[i] >= PLAYED_CLEAR && named == id);
    }
    return (found);
}

/* Each reference of a is one of b too. */
static bool is_within(const model_t *m, const model_entity_t *a,
    const model_entity_t *b)
{
    const played_layout_t *l;
    uint64_t id;
    bool ok = true;

    for (uint32_t i = 0; i < 3 * m->type_count; i++) {
        l = m->types[i / 3].l;
        memcpy(&id, a->v[i / 3].bytes + l->ref_at[i % 3], sizeof(id));
        if (id && l->ref[i % 3] >= PLAYED_CLEAR)
            ok = ok && (model_names(m, b, i / 3, id)
                || !model_names(m, a, i / 3, id));
    }
    return (ok);
}

/*
** The first field of the first value clears, and names a dead entity. The
** barrier writes 0 to it before the cascades of an entity whose references
** it changed. If the change only took references, it writes 0 or not, by the
** order of those from before.
*/
static bool is_blank(const model_t *m, const model_watcher_t *k, uint32_t e)
{
    const played_layout_t *l;
    uint32_t i = 0;
    uint64_t id;

    while (i < k->terms && (k->oper[i] != BRIDGE_AND
        || !m->types[k->type[i]].l->size))
        i++;
    if (i == k->terms || (is_within(m, &m->was[e], &m->mid[e])
        && is_within(m, &m->mid[e], &m->was[e])))
        return (false);
    l = m->types[k->type[i]].l;
    memcpy(&id, m->mid[e].v[k->type[i]].bytes, sizeof(id));
    for (uint32_t n = 0; n < m->count; n++)
        if (m->made[n] == id && m->mid[n].state != MODEL_DEAD)
            return (false);
    return (l->ref[0] == PLAYED_CLEAR && !l->ref_at[0]);
}

/*
** Tells the entity at place n of the barrier. The cascades come after the
** changes: with late, the trigger is of what a cascade made of the entity,
** and a barrier gives the entities of its cascades in any order.
*/
static void tell_one(model_t *m, model_watcher_t *k, uint32_t n, bool late)
{
    const uint32_t e = m->met[n];
    const model_entity_t *was = late ? &m->mid[e] : &m->was[e];
    model_trigger_t *last = k->told_count > k->told_from
        ? &k->told[k->told_count - 1] : nullptr;
    model_trigger_t one = { .e = e, .loose = late };

    if (late ? !m->doomed[e] : n >= m->cascaded)
        return;
    one.events = get_events(k, was, late ? &m->now[e] : &m->mid[e],
        late ? 0 : m->attached[e]);
    if (one.events & BRIDGE_ON_LEAVE)
        one.value = get_removed(m, k, was, &one.held);
    if (one.held && late && is_blank(m, k, e)) {
        one.fades = is_within(m, &m->mid[e], &m->was[e]);
        one.value *= one.fades;
    }
    if (!one.events)
        return;
    if (last && last->e == e && !late && !last->loose) {
        last->events |= one.events;
        last->held = one.held ? one.held : last->held;
        last->value = one.held ? one.value : last->value;
    } else
        k->told[k->told_count++] = one;
}

void model_tell(model_t *m)
{
    for (uint32_t i = 0; i < m->watcher_count; i++)
        for (uint32_t n = 0; n < 2 * m->met_count; n++)
            if (m->watchers[i].events != BRIDGE_ON_MESSAGE)
                tell_one(m, &m->watchers[i], n % m->met_count,
                    n >= m->met_count);
}
