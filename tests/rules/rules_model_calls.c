/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_model.h"

/* The calls, by how often each comes of 20. */
static const uint8_t KINDS[20] = { PLAYED_SPAWN, PLAYED_SPAWN, PLAYED_SPAWN,
    PLAYED_DESTROY, PLAYED_DESTROY, PLAYED_ATTACH, PLAYED_ATTACH,
    PLAYED_ATTACH, PLAYED_ATTACH, PLAYED_ATTACH, PLAYED_ATTACH,
    PLAYED_ATTACH, PLAYED_DETACH, PLAYED_DETACH, PLAYED_DETACH, PLAYED_CLONE,
    PLAYED_CLONE, PLAYED_RESIZE, PLAYED_SEND, PLAYED_HOLDERS };

/* Draws an entity that is made by then, or 1 of 16 times an id of none. */
static uint32_t draw_turn(const model_t *m, rules_rng_t *r)
{
    if (!rules_below(r, 16))
        return (rules_below(r, 2) ? PLAYED_OLD : PLAYED_PAST);
    return (1 + rules_below(r, m->planned - 1));
}

/*
** An entity that is gone, whose index a later one has. The holders of the later
** one are not its own. Any entity if there is none.
*/
static uint32_t draw_gone(const model_t *m, rules_rng_t *r)
{
    const uint32_t first = rules_below(r, m->count);

    for (uint32_t i = 0; i < m->count; i++) {
        const uint32_t e = (first + i) % m->count;

        for (uint32_t k = e + 1; e && k < m->count; k++)
            if ((uint32_t)m->made[k] == (uint32_t)m->made[e])
                return (e);
    }
    return (draw_turn(m, r));
}

/* Gives a type that the call can name, or UINT32_MAX. */
static uint32_t draw_type(const model_t *m, rules_rng_t *r, uint32_t kind)
{
    const uint32_t k = rules_below(r, m->type_count);
    const model_type_t *type = &m->types[k];
    bool fits = type->storage != BRIDGE_MESSAGE;

    if (kind == PLAYED_SEND)
        fits = !fits;
    else if (kind == PLAYED_RESIZE)
        fits = fits && type->l->list;
    else if (kind == PLAYED_HOLDERS)
        fits = type->l->ref[0] != 0;
    return (fits ? k : UINT32_MAX);
}

/* Draws 1 call: planned_play of tests/modules/planned_play.c follows it. */
bool model_draw_call(model_t *m, rules_rng_t *r, uint32_t *w)
{
    const uint32_t kind = KINDS[rules_below(r, sizeof(KINDS))];
    uint32_t more;

    w[0] = m->planned < 6 ? (uint32_t)PLAYED_SPAWN : kind;
    w[0] = m->resizes ? (uint32_t)PLAYED_RESIZE : w[0];
    w[1] = w[0] == PLAYED_SPAWN ? 0 : draw_turn(m, r);
    if (w[0] == PLAYED_DESTROY && !rules_below(r, 4))
        w[1] = PLAYED_NEXT + rules_below(r, 8);
    if (w[0] == PLAYED_HOLDERS && m->count && rules_below(r, 2))
        w[1] = draw_gone(m, r);
    w[2] = 0;
    w[3] = w[0] == PLAYED_RESIZE ? rules_below(r, 13) : rules_below(r, 8)
        * rules_below(r, 1000);
    if (w[0] == PLAYED_CLONE) {
        w[1] = 1 + rules_below(r, m->planned - 4);
        w[2] = 1 + rules_below(r, 4);
    }
    more = w[0] == PLAYED_SPAWN ? 1 : w[2];
    if (m->planned + more >= MODEL_PLANNED)
        return (false);
    m->planned += more;
    if (w[0] != PLAYED_SPAWN && w[0] != PLAYED_CLONE
        && w[0] != PLAYED_DESTROY)
        w[2] = draw_type(m, r, w[0]);
    if (w[2] < MODEL_TYPES && m->types[w[2]].storage == BRIDGE_SINGLETON
        && (w[0] == PLAYED_ATTACH || w[0] == PLAYED_DETACH
        || w[0] == PLAYED_RESIZE))
        w[1] = 0;
    return (w[2] != UINT32_MAX);
}

static void write_line(model_t *m, uint32_t f, uint32_t a)
{
    char line[PLAN_LINE];
    int at = snprintf(line, sizeof(line), "c %u %u ", a, f + 1);

    for (uint32_t i = 0; i < MODEL_CALLS * PLAYED_WORDS; i++)
        at += snprintf(line + at, sizeof(line) - (size_t)at, "%s%u",
            i ? "," : "", m->calls[f][a][i / PLAYED_WORDS]
            .w[i % PLAYED_WORDS]);
    plan_add(&m->plan, "%s", line);
}

static bool has_list(const model_t *m)
{
    for (uint32_t k = 0; k < m->type_count; k++)
        if (m->types[k].storage != BRIDGE_MESSAGE && m->types[k].l->list)
            return (true);
    return (false);
}

/*
** Draws the calls of each frame. The last one only resizes lists, so no other
** call tells that a table changed.
*/
static void draw_frames(model_t *m, rules_rng_t *r)
{
    for (uint32_t i = 0; i < MODEL_FRAMES * MODEL_ACTORS; i++) {
        m->resizes = i / MODEL_ACTORS + 1 == MODEL_FRAMES && has_list(m);
        for (uint32_t c = 0; c < MODEL_CALLS; c++)
            while (!model_draw_call(m, r, m->calls[i / MODEL_ACTORS]
                [i % MODEL_ACTORS][c].w))
                continue;
        write_line(m, i / MODEL_ACTORS, i % MODEL_ACTORS);
    }
    m->resizes = false;
}

/* Draws the actors, and what each calls at each frame, in run order. */
void model_draw_calls(model_t *m, rules_rng_t *r)
{
    char all[32] = "0";

    m->planned = 1;
    for (uint32_t i = 1; i < m->type_count; i++)
        snprintf(all + strlen(all), 4, ",%u", i);
    for (uint32_t a = 0; a < MODEL_ACTORS; a++) {
        m->alone[a] = !rules_below(r, 3);
        plan_add(&m->plan, "a %u %s", m->alone[a] ? BRIDGE_RUN_EXCLUSIVE
            : BRIDGE_RUN_SHARED, all);
    }
    draw_frames(m, r);
}
