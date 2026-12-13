/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_view.h"

constexpr uint32_t WALK_TABLES = UINT32_MAX;

static const storage_type_t *get_type(const storage_t *r,
    const bridge_system_term_t *t)
{
    return (r->w->listed[t->type]->type);
}

static bool passes(const storage_t *r, const bridge_match_t *q, uint64_t id)
{
    const bridge_system_term_t *t = q->terms;
    bool owed = false;
    bool has;

    for (uint32_t i = 0; i < q->count; i++) {
        has = storage_has_type(r, id, get_type(r, &t[i]));
        if (t[i].oper == BRIDGE_OR) {
            owed = (!i || t[i - 1].oper != BRIDGE_OR || owed) && !has;
            continue;
        }
        if (owed || (t[i].oper == BRIDGE_AND && !has)
            || (t[i].oper == BRIDGE_NOT && has))
            return (false);
    }
    return (!owed);
}

static uint32_t pick_lead(const storage_t *r, const bridge_match_t *q)
{
    const storage_type_t *type;
    uint32_t best = WALK_TABLES;
    uint32_t t;

    for (uint32_t i = 0; i < q->count; i++) {
        type = get_type(r, &q->terms[i]);
        if (q->terms[i].oper == BRIDGE_OR || (q->terms[i].oper == BRIDGE_AND
            && type->kept != BRIDGE_SPARSE_SET))
            return (WALK_TABLES);
        if (q->terms[i].oper != BRIDGE_AND)
            continue;
        t = r->set_table[type->slot];
        if (best == WALK_TABLES || (best && (!t
            || r->tables[t].rows < r->tables[best].rows)))
            best = t;
    }
    return (best);
}

static void take_table(const storage_t *r, storage_match_t *m, uint32_t t)
{
    const table_t *tab = &r->tables[t];
    uint64_t id;

    for (uint32_t row = 0; row < tab->rows; row++) {
        id = get_who(r, tab)[row];
        if (!passes(r, m->query, id))
            continue;
        if (m->out && m->count < m->max)
            m->out[m->count] = id;
        m->count++;
    }
}

int storage_match(const storage_t *r, storage_match_t *m)
{
    uint32_t lead = pick_lead(r, m->query);

    m->count = 0;
    if (lead != WALK_TABLES && lead)
        take_table(r, m, lead);
    for (uint32_t t = 1; lead == WALK_TABLES && t < r->table_high; t++)
        if (!r->tables[t].set)
            take_table(r, m, t);
    return (m->count);
}
