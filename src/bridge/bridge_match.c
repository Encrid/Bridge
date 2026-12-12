/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_inside.h"
#include "say.h"

static const bool TAKEN[UINT8_MAX + 1] = {
    [BRIDGE_AND] = true, [BRIDGE_NOT] = true, [BRIDGE_OPTIONAL] = true,
    [BRIDGE_OR] = true
};

static int check_type(bridge_world_t *w, const bridge_system_term_t *t,
    uint32_t i)
{
    if (t->type < w->listed_count)
        return (0);
    say_error(w, "no query matches: term %u names type %u, and the world "
        "has %u", i, t->type, w->listed_count);
    return (1);
}

static int check_term(bridge_world_t *w, const bridge_system_term_t *t,
    uint32_t i)
{
    const declared_type_t *c = w->listed[t->type];

    if (!TAKEN[t->oper]) {
        say_error(w, "no query matches: term %u: its operator is %u, and a "
            "match takes BRIDGE_AND, BRIDGE_NOT, BRIDGE_OPTIONAL and "
            "BRIDGE_OR", i, t->oper);
        return (1);
    }
    if (t->oper != BRIDGE_OPTIONAL && c->storage >= BRIDGE_DIRECT_INDEXED)
        say_error(w, "no query matches: term %u: '%s' is kept in no table "
            "and no sparse set, so it is stated optional", i, c->name);
    else if (t->oper == BRIDGE_OR && c->storage == BRIDGE_SPARSE_SET)
        say_error(w, "no query matches: term %u: '%s' is kept in no table, "
            "and a group of BRIDGE_OR selects tables", i, c->name);
    else
        return (0);
    return (1);
}

static int check_groups(bridge_world_t *w, const bridge_match_t *q)
{
    uint32_t i = 0;
    uint32_t start;

    while (i < q->count) {
        start = i;
        while (i < q->count && q->terms[i].oper == BRIDGE_OR)
            i++;
        if (i - start == 1) {
            say_error(w, "no query matches: term %u is a group of BRIDGE_OR "
                "alone, which BRIDGE_AND states", start);
            return (1);
        }
        i += i == start;
    }
    return (0);
}

static int check_query(bridge_world_t *w, const bridge_match_t *q)
{
    if (!q || !q->terms || !q->count) {
        say_error(w, "no query matches: it gives no term");
        return (1);
    }
    if (q->count > w->max_terms) {
        say_error(w, "no query matches: it gives %u terms, and [budget] "
            "terms is %u", q->count, w->max_terms);
        return (1);
    }
    for (uint32_t i = 0; i < q->count; i++)
        if (check_type(w, &q->terms[i], i) || check_term(w, &q->terms[i], i))
            return (1);
    return (check_groups(w, q));
}

int bridge_match(bridge_world_t *w, const bridge_match_t *query,
    uint64_t *out, int max)
{
    storage_match_t m = { query, out, max, 0 };
    bool owner;
    int result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner && !check_query(w, query))
        result = storage_match(w->storage, &m);
    bridge_leave(w, owner);
    return (result);
}
