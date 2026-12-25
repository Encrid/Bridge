/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_model.h"

/* Starts a barrier: what the world holds now is what it held before it. */
void model_begin(model_t *m)
{
    memcpy(m->was, m->now, sizeof(m->was));
    memset(m->attached, 0, sizeof(m->attached));
    memset(m->dropped, 0, sizeof(m->dropped));
    memset(m->early, 0, sizeof(m->early));
    memset(m->source, 0, sizeof(m->source));
    m->soon = 0;
    memset(m->doomed, 0, sizeof(m->doomed));
    memset(m->resized, 0, sizeof(m->resized));
    m->met_count = 0;
}

/* An observer hears of the entities in the order in which they changed. */
void model_meet(model_t *m, uint32_t e)
{
    for (uint32_t i = 0; i < m->met_count; i++)
        if (m->met[i] == e)
            return;
    m->met[m->met_count++] = e;
}

/* Clears each field of clear that names nothing. Tells if a cascade does. */
static bool follow(model_t *m, uint32_t e, bool clears)
{
    const uint64_t none = 0;
    const played_layout_t *l;
    bool doomed = false;
    uint8_t *at;
    uint64_t id;

    for (uint32_t i = 0; i < 3 * m->type_count; i++) {
        l = m->types[i / 3].l;
        at = m->now[e].v[i / 3].bytes + l->ref_at[i % 3];
        memcpy(&id, at, sizeof(id));
        if (!(m->now[e].has >> i / 3 & 1) || !id
            || model_find(m, id) != UINT32_MAX)
            continue;
        doomed = doomed || l->ref[i % 3] == PLAYED_CASCADE;
        if (clears && l->ref[i % 3] == PLAYED_CLEAR)
            memcpy(at, &none, sizeof(none));
    }
    return (doomed && m->now[e].state == MODEL_ALIVE);
}

/*
** A known fault, to go with its repair in src/storage/storage_clone.c: a
** toggle that a clone skips takes the bit of the source, if an attach gives
** it to the copy in the same barrier.
*/
static void take_known(model_t *m, uint32_t e)
{
    const model_entity_t *from = &m->was[m->source[e]];

    for (uint32_t k = 0; from->state == MODEL_ALIVE && k < m->type_count; k++)
        if (m->types[k].storage == BRIDGE_TOGGLE && from->has >> k & 1
            && (m->types[k].skip || m->types[k].keep)
            && m->now[e].has >> k & 1 && !from->v[k].on) {
            m->now[e].v[k].on = false;
            m->known++;
        }
}

/*
** Ends a barrier. Each living entity whose field of cascade names nothing
** goes, in turn. Then each field of clear that names nothing is 0.
*/
void model_end(model_t *m)
{
    bool more = true;

    for (uint32_t e = 1; e < m->count; e++)
        if (m->source[e])
            take_known(m, e);
    m->cascaded = m->met_count;
    memcpy(m->mid, m->now, sizeof(m->mid));
    while (more) {
        more = false;
        for (uint32_t e = 1; e < m->count; e++) {
            if (m->now[e].state != MODEL_ALIVE || !follow(m, e, false))
                continue;
            model_drop(m, e);
            m->doomed[e] = true;
            more = true;
        }
    }
    for (uint32_t e = 0; e < m->count; e++) {
        if (m->now[e].state != MODEL_DEAD)
            (void)follow(m, e, true);
        m->strays_most += m->dropped[e] ? m->resized[e] : 0;
    }
    model_tell(m);
}
