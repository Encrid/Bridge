/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_WRITTEN_H
    #define BRIDGE_SRC_STORAGE_WRITTEN_H

    #include "bridge_cut.h"
    #include "storage_reach.h"
    #include "storage_set.h"
    #include "storage_sets.h"

typedef struct {
    const storage_terms_t *q;
    uint32_t type;
    uint32_t at;
    bool apart;
} written_t;

static inline written_t walk_written(const storage_t *r,
    const bridge_system_t *s, uint32_t k)
{
    const storage_terms_t *q = s->matched;
    const system_term_t *term = &s->term[k];
    const storage_type_t *type = term->touches->type;
    bool apart = q->matched && (term->stated == BRIDGE_TARGET_AND
        || r->tables[q->list[0]].set);

    apart = apart && (type->kept == BRIDGE_TABLE
        || type->kept == BRIDGE_TOGGLE);
    return ((written_t){ .q = q, .type = type->id,
        .apart = apart & !BRIDGE_CUT(written_apart) });
}

static inline uint32_t next_written(const storage_t *r, written_t *w)
{
    if (!w->apart) {
        w->at++;
        return (w->at <= w->q->matched ? w->q->list[w->at - 1u] : 0);
    }
    do
        w->at++;
    while (w->at < r->table_high && (!r->tables[w->at].live
        || !set_has(get_set(r, w->at), w->type)));
    return (w->at < r->table_high ? w->at : 0);
}

#endif
