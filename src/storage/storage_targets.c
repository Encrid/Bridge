/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "storage_publish.h"
#include "storage_ref.h"

static bool follows_to(const row_test_t *x, uint32_t i)
{
    const system_term_t *term = &x->sys->term[i];
    const storage_type_t *holder = x->r->types[x->s->type[term->follows]];
    uint32_t to = get_value(x->r, (uint32_t)x->id, holder);
    uint64_t id = *ref_field(x->r, to, holder->ref_at[term->field]);

    return (storage_has_type(x->r, id, x->r->types[x->s->type[i]]));
}

static bool passes(const row_test_t *x)
{
    const storage_type_t *type;
    enum bridge_oper oper;
    bool hit;

    for (uint32_t i = 0; i < x->s->count; i++) {
        oper = x->sys->term[i].stated;
        type = x->r->types[x->s->type[i]];
        if (oper >= BRIDGE_TARGET_AND)
            hit = follows_to(x, i);
        else if ((x->led || type->kept == BRIDGE_SPARSE_SET)
            && oper != BRIDGE_OPTIONAL)
            hit = storage_has_type(x->r, x->id, type);
        else
            continue;
        if (hit != (oper == BRIDGE_AND || oper == BRIDGE_TARGET_AND))
            return (false);
    }
    return (true);
}

static int list_table(publish_t *p, row_test_t *x, uint32_t t,
    uint32_t *count)
{
    const table_t *tab = &p->r->tables[t];
    uint64_t id;

    x->led = tab->set && !BRIDGE_CUT(storage_aim_led);
    for (uint32_t row = 0; row < tab->rows; row++) {
        id = get_who(p->r, tab)[row];
        x->id = id;
        if (!passes(x))
            continue;
        if (p->at + 8u > p->end)
            return (1);
        memcpy(p->m->priv + p->at, &id, 8);
        p->at += 8u;
        (*count)++;
    }
    return (0);
}

static int list_query(publish_t *p, bridge_system_t *sys, uint32_t q)
{
    storage_terms_t *s = sys->matched;
    bridge_query_t *slot = (bridge_query_t *)(p->m->priv + p->m->spans) + q;
    row_test_t x = { p->r, sys, s, 0, false };
    uint32_t lead = s->picks ? storage_pick_lead(p->r, s) : 0;
    const uint32_t *list = s->picks ? &lead : s->list;
    uint32_t tables = s->picks ? lead != 0 : s->matched;
    uint32_t count = 0;

    p->at = (p->at + 7u) & ~7ull;
    slot->at = (uint32_t)p->at;
    for (uint32_t k = 0; k < tables; k++)
        if (list_table(p, &x, list[k], &count))
            return (1);
    slot->spans = count;
    s->lead_rows = count > 0;
    return (0);
}

int storage_publish_targets(publish_t *p)
{
    bridge_system_t *sys;

    for (uint32_t q = 0; q < p->m->system_count; q++) {
        sys = p->m->systems[q];
        if (!sys->matched || !sys->matched->follows)
            continue;
        if (list_query(p, sys, q)) {
            p->full = sys->name;
            return (1);
        }
    }
    return (0);
}
