/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_model.h"

/* Each holder of a type that no table keeps comes 1 time, by its index. */
bool model_judge_cells(const model_t *m, uint32_t k, rules_try_t *t)
{
    static bridge_cell_t cells[PLAYED_MADE];
    const bool lone = m->types[k].storage == BRIDGE_SINGLETON;
    const int n = bridge_read_cells(m->w.h.w, m->types[k].type, cells,
        PLAYED_MADE);
    int at = 0;
    uint32_t e;

    for (e = !lone; e < (lone ? 1 : m->count); e++)
        at += m->now[e].state != MODEL_DEAD && m->now[e].has >> k & 1;
    if (n != at)
        return (kept_fail(t, "type %u has %d cells, and the model %d", k, n,
            at));
    for (int i = 0; i < n; i++) {
        e = lone ? 0 : model_get_turn(m, cells[i].id);
        if (e == UINT32_MAX || !(m->now[e].has >> k & 1)
            || (i && (uint32_t)cells[i].id <= (uint32_t)cells[i - 1].id)
            || (m->types[k].l->size && !model_is_value(m, e, k,
            cells[i].value)))
            return (kept_fail(t, "type %u: cell %d is wrong", k, i));
    }
    return (true);
}

/* The last term comes first, so terms come after the group of BRIDGE_OR. */
static void turn_query(model_query_t *q)
{
    const model_query_t was = *q;

    for (uint32_t i = 0; i < q->count; i++) {
        q->type[i] = was.type[q->count - 1u - i];
        q->oper[i] = was.oper[q->count - 1u - i];
    }
}

/*
** Draws a query that a match takes. A group of BRIDGE_OR has 2 types of a
** table, a type of no table and no set is optional, and a message has no
** term.
*/
uint32_t model_draw_query(const model_t *m, rules_rng_t *r,
    model_query_t *q)
{
    const uint32_t most = 1 + rules_below(r, 4);
    enum bridge_storage kept;
    uint32_t group = 0;

    for (uint32_t i = 0; i < 8 && q->count < most; i++) {
        q->type[q->count] = rules_below(r, m->type_count);
        kept = m->types[q->type[q->count]].storage;
        if (kept == BRIDGE_MESSAGE)
            continue;
        q->oper[q->count] = kept == BRIDGE_SINGLETON
            || kept == BRIDGE_DIRECT_INDEXED ? BRIDGE_OPTIONAL
            : (enum bridge_oper)(1 + rules_below(r, 3));
        q->count++;
    }
    group = rules_below(r, m->type_count - 1);
    if (rules_below(r, 3) || m->types[group].storage != BRIDGE_TABLE
        || m->types[group + 1].storage != BRIDGE_TABLE)
        return (q->count);
    for (uint32_t i = 0; i < 2; i++, q->count++) {
        q->type[q->count] = group + i;
        q->oper[q->count] = BRIDGE_OR;
    }
    if (rules_below(r, 2))
        turn_query(q);
    return (q->count);
}

/* With no term that selects, a query walks the entities of the tables. */
bool model_passes(const model_t *m, const model_query_t *q, uint32_t e)
{
    bool selects = false;
    bool grouped = false;
    bool found = false;
    bool ok = m->now[e].state != MODEL_DEAD;
    bool has;

    for (uint32_t i = 0; i < q->count; i++) {
        has = m->now[e].has >> q->type[i] & 1;
        ok = ok && (q->oper[i] != BRIDGE_AND || has)
            && (q->oper[i] != BRIDGE_NOT || !has);
        grouped = grouped || q->oper[i] == BRIDGE_OR;
        found = found || (q->oper[i] == BRIDGE_OR && has);
        selects = selects || q->oper[i] == BRIDGE_AND
            || q->oper[i] == BRIDGE_OR;
    }
    return (ok && (!grouped || found) && (selects || model_get_set(m, e)));
}

/* A match of the host gives each entity that passes the terms, 1 time. */
bool model_judge_match(model_t *m, rules_rng_t *r, rules_try_t *t)
{
    model_query_t q = {};
    bridge_system_term_t terms[6] = {};
    uint64_t ids[PLAYED_MADE];
    bool seen[PLAYED_MADE] = {};
    int want = 0;
    uint32_t e;
    int n;

    if (!model_draw_query(m, r, &q))
        return (true);
    for (uint32_t i = 0; i < q.count; i++)
        terms[i] = (bridge_system_term_t){ m->types[q.type[i]].type,
            BRIDGE_READ, (uint8_t)q.oper[i], 0 };
    for (e = 1; e < m->count; e++)
        want += model_passes(m, &q, e);
    n = bridge_match(m->w.h.w, &(bridge_match_t){ terms, q.count, 0 }, ids,
        PLAYED_MADE);
    for (int i = 0; i < n && i < (int)PLAYED_MADE; i++) {
        e = model_get_turn(m, ids[i]);
        if (e == UINT32_MAX || seen[e] || !model_passes(m, &q, e))
            return (kept_fail(t, "a match of %u terms gives entity %u",
                q.count, e));
        seen[e] = true;
    }
    return (n == want || kept_fail(t, "a match of %u terms, from %u.%u, gives "
        "%d entities, and the model %d", q.count, q.type[0],
        (uint32_t)q.oper[0], n, want));
}
