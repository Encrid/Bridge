/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_model.h"

/* A field that names a source of the call names the copy of it. */
static void name_copies(const model_t *m, const uint32_t *w, uint32_t first,
    uint32_t k, model_value_t *v)
{
    const played_layout_t *l = m->types[k].l;
    uint64_t id;

    for (uint32_t i = 0; i < 3 && l->ref[i]; i++) {
        memcpy(&id, v->bytes + l->ref_at[i], sizeof(id));
        for (uint32_t s = 0; s < w[2]; s++)
            if (id && id == m->made[w[1] + s]) {
                memcpy(v->bytes + l->ref_at[i], &m->made[first + s],
                    sizeof(id));
                break;
            }
    }
}

/* Copies what each source held before the barrier, if it was alive. */
void model_clone(model_t *m, const uint32_t *w)
{
    const uint32_t first = m->count;
    const model_entity_t *from;
    model_entity_t *to;

    for (uint32_t s = 0; s < w[2]; s++)
        model_spawn(m);
    for (uint32_t s = 0; s < w[2]; s++) {
        from = &m->was[w[1] + s];
        to = &m->now[first + s];
        m->source[first + s] = w[1] + s;
        for (uint32_t k = 0; from->state == MODEL_ALIVE
            && to->state == MODEL_ALIVE && k < m->type_count; k++) {
            if (!(from->has >> k & 1) || m->types[k].keep || m->types[k].skip)
                continue;
            to->has |= 1u << k;
            m->attached[first + s] |= 1u << k;
            to->v[k] = from->v[k];
            m->dark += !from->v[k].on;
            to->v[k].room = m->types[k].l->room;
            if (to->v[k].count > to->v[k].room)
                to->v[k].room = to->v[k].count;
            name_copies(m, w, first, k, &to->v[k]);
        }
        model_meet(m, first + s);
    }
}

/* A holder names the id in a field that clears or cascades. */
static bool names(const model_t *m, uint32_t e, uint32_t k, uint64_t id)
{
    const played_layout_t *l = m->types[k].l;
    uint64_t named;
    bool found = false;

    for (uint32_t i = 0; i < 3 && m->was[e].has >> k & 1; i++) {
        memcpy(&named, m->was[e].v[k].bytes + l->ref_at[i], sizeof(named));
        found = found || (l->ref[i] >= PLAYED_CLEAR && named == id);
    }
    return (found);
}

/* Lists the holders of entity w[1] in type w[2], as of the last barrier. */
static void hold(model_t *m, const uint32_t *w)
{
    const bool alive = w[1] < m->count && m->was[w[1]].state != MODEL_DEAD;
    uint32_t n = 0;
    uint32_t sum = 0;

    for (uint32_t e = 0; alive && e < m->count; e++)
        if (names(m, e, w[2], m->made[w[1]])) {
            n++;
            sum += (uint32_t)m->made[e] * 0x9e3779b1u;
        }
    m->held[m->held_count++ % MODEL_TOLD] = (model_said_t){ { n, sum } };
}

static void send(model_t *m, const uint32_t *w)
{
    uint8_t value[PLAYED_SIZE];
    model_said_t *k = &m->sent[m->sent_count % MODEL_TOLD];

    played_fill(value, m->types[w[2]].l, m->types[w[2]].l->size ? w[3] : 0,
        m->made, m->count);
    k->arg[0] = w[2];
    memcpy(&k->arg[1], value, 4);
    m->sent_count++;
}

/* The turn of the entity that a call names, also of one that comes later. */
static uint32_t find_turn(const model_t *m, uint32_t turn)
{
    const uint64_t id = played_id(m->made, m->count, turn);

    for (uint32_t e = 0; turn >= PLAYED_NEXT && e < m->soon; e++)
        if (m->made[e] == id)
            return (e);
    return (turn < m->count ? turn : UINT32_MAX);
}

/* A call that changes nothing: its entity is dead, or a husk. */
static bool is_stray(model_t *m, const uint32_t *w, uint32_t e)
{
    if (e == UINT32_MAX || m->now[e].state == MODEL_DEAD)
        return (true);
    if (m->now[e].state == MODEL_ALIVE || w[0] >= PLAYED_DETACH)
        return (false);
    m->dropped[e] |= w[0] == PLAYED_DESTROY;
    return (true);
}

static void change(model_t *m, const uint32_t *w)
{
    const uint32_t e = find_turn(m, w[1]);

    if (e == UINT32_MAX && w[1] >= PLAYED_NEXT)
        m->barred++;
    else if (e != UINT32_MAX && e >= m->count) {
        m->strays += m->early[e];
        m->early[e] = true;
        m->reached[PLAYED_CALLS]++;
    } else if (!(w[0] >= PLAYED_ATTACH && !w[1]) && is_stray(m, w, e))
        m->strays++;
    else if (w[0] == PLAYED_DESTROY)
        model_drop(m, e);
    else
        model_change(m, e, w);
}

/* Follows 1 call of the module: planned_play of the module makes it. */
void model_call(model_t *m, const uint32_t *w)
{
    m->reached[w[0]]++;
    if (w[0] == PLAYED_SPAWN)
        model_spawn(m);
    else if (w[0] == PLAYED_CLONE)
        model_clone(m, w);
    else if (w[0] == PLAYED_HOLDERS)
        hold(m, w);
    else if (w[0] == PLAYED_SEND)
        send(m, w);
    else
        change(m, w);
}
