/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_model.h"

/* A term selects what the system walks. */
static bool selects(const model_t *m, const model_query_t *q)
{
    for (uint32_t i = 0; i < q->count; i++)
        if (q->oper[i] == BRIDGE_AND || (q->oper[i] == BRIDGE_OR
            && m->types[q->type[i]].storage != BRIDGE_SPARSE_SET))
            return (true);
    return (false);
}

/*
** The systems walk in a phase of their own, after the barrier of the calls.
** Some are skipped while no table that they walk has a row.
*/
void model_draw_systems(model_t *m, rules_rng_t *r)
{
    char terms[64];
    int at;

    m->system_count = rules_below(r, MODEL_SYSTEMS + 1);
    for (uint32_t i = 0; i < m->system_count; i++) {
        m->systems[i] = (model_query_t){};
        while (!model_draw_query(m, r, &m->systems[i]))
            continue;
        at = 0;
        for (uint32_t k = 0; k < m->systems[i].count; k++)
            at += snprintf(terms + at, sizeof(terms) - (size_t)at,
                "%s%u.1.%u", k ? "," : "", m->systems[i].type[k],
                (uint32_t)m->systems[i].oper[k]);
        m->skips[i] = selects(m, &m->systems[i]) && rules_below(r, 2);
        plan_add(&m->plan, "n %u", m->skips[i]);
        plan_add(&m->plan, "s present %s - -", terms);
    }
}

/* How many entities have a type. */
static uint32_t count_holders(const model_t *m, uint32_t k)
{
    uint32_t n = 0;

    for (uint32_t e = 1; e < m->count; e++)
        n += m->now[e].state != MODEL_DEAD && m->now[e].has >> k & 1;
    return (n);
}

/*
** The rows that a system walks: those of each table that passes the terms of
** the tables, or those of the smallest set if no such term selects. The walk
** of the module makes the tests of the sets: docs/extern/bridge_abi.h.md,
** *bridge_term_t*.
*/
static uint32_t count_rows(const model_t *m, const model_query_t *q)
{
    model_query_t tables = {};
    uint32_t least = UINT32_MAX;
    uint32_t n = 0;
    uint32_t held;
    bool selects = false;

    for (uint32_t i = 0; i < q->count; i++) {
        held = count_holders(m, q->type[i]);
        if (m->types[q->type[i]].storage == BRIDGE_SPARSE_SET) {
            if (q->oper[i] == BRIDGE_AND && held < least)
                least = held;
            continue;
        }
        selects = selects || q->oper[i] == BRIDGE_AND
            || q->oper[i] == BRIDGE_OR;
        tables.type[tables.count] = q->type[i];
        tables.oper[tables.count++] = q->oper[i];
    }
    if (!selects && least != UINT32_MAX)
        return (least);
    for (uint32_t e = 1; e < m->count; e++)
        n += model_get_set(m, e) && model_passes(m, &tables, e);
    return (n);
}

/*
** Each system says 1 time how many rows it walks, or it is skipped. Those that
** run have the places from 0, and one that is skipped has none.
*/
bool model_judge_systems(const model_t *m, rules_try_t *t)
{
    char name[4] = "sa";
    const plan_record_t *k;
    uint32_t want;
    uint32_t at;
    uint32_t len;
    uint32_t places = 0;

    for (uint32_t i = 0; i < m->system_count; i++) {
        name[1] = (char)('a' + i);
        want = count_rows(m, &m->systems[i]);
        at = 0;
        do {
            k = model_find_record(&at, "ran");
            len = k ? (uint32_t)strlen(k->system) : 0;
        } while (k && (len < 2 || strcmp(k->system + len - 2, name)));
        if (m->skips[i] && !want && !k)
            continue;
        if (!k || k->arg[0] != want || (m->skips[i] && !want))
            return (kept_fail(t, "system '%s' of %u terms, from %u.%u, walks "
                "%u rows, and the model %u", name, m->systems[i].count,
                m->systems[i].type[0], (uint32_t)m->systems[i].oper[0],
                k ? k->arg[0] : UINT32_MAX, want));
        places |= 1u << k->place % 32;
    }
    return (!(places & (places + 1)) || kept_fail(t, "the systems that run "
        "have the places %#x", places));
}
