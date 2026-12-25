/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_model.h"

/* The turn of the entity of an id, or UINT32_MAX. */
uint32_t model_find(const model_t *m, uint64_t id)
{
    for (uint32_t e = 0; e < m->count; e++)
        if (m->made[e] == id && (!e || m->now[e].state != MODEL_DEAD))
            return (e);
    return (UINT32_MAX);
}

/*
** A new entity is there at once, and holds nothing. It is dead if a call
** before this one of the same barrier destroyed its id.
*/
void model_spawn(model_t *m)
{
    m->now[m->count] = (model_entity_t){ .state = m->early[m->count]
        ? MODEL_DEAD : MODEL_ALIVE };
    m->was[m->count] = (model_entity_t){};
    m->count++;
}

/* An entity goes, with all but the types that stay. */
void model_drop(model_t *m, uint32_t e)
{
    model_entity_t *x = &m->now[e];

    for (uint32_t k = 0; k < m->type_count; k++)
        if (!m->types[k].keep)
            x->has &= ~(1u << k);
    x->state = x->has ? MODEL_HUSK : MODEL_DEAD;
    m->dropped[e] = true;
    model_meet(m, e);
}

/* The value that the module hands over, as the row keeps it. */
static model_value_t make_value(const model_t *m, uint32_t k, uint32_t seed)
{
    const played_layout_t *l = m->types[k].l;
    model_value_t v = { .on = true, .room = l->room };

    if (!l->size)
        return (v);
    played_fill(v.bytes, l, seed, m->made, m->count);
    v.count = played_count(l, seed);
    played_items(v.items, l, seed);
    if (v.count > v.room)
        v.room = v.count;
    return (v);
}

/* An attach, a detach or a resize of type w[2] of entity e. */
void model_change(model_t *m, uint32_t e, const uint32_t *w)
{
    const uint32_t bit = 1u << w[2];
    model_entity_t *x = &m->now[e];
    model_value_t *v = &x->v[w[2]];
    const bool on = !(x->has & bit) || v->on;
    const uint32_t room = m->types[w[2]].l->room;

    m->resized[e] += w[0] == PLAYED_RESIZE;
    if (w[0] == PLAYED_ATTACH) {
        m->again += !(x->has & bit) && m->was[e].has & bit
            && !m->was[e].v[w[2]].on;
        *v = make_value(m, w[2], w[3]);
        v->on = on;
        x->has |= bit;
        m->attached[e] |= bit;
    } else if (w[0] == PLAYED_DETACH) {
        x->has &= ~bit;
        m->attached[e] &= ~bit;
        if (!x->has && x->state == MODEL_HUSK)
            model_drop(m, e);
    } else if (x->has & bit) {
        v->room = w[3] > room ? w[3] : room;
        v->count = v->count < w[3] ? v->count : w[3];
    }
    if (w[0] != PLAYED_RESIZE)
        model_meet(m, e);
}
