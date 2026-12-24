/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_LISTED_H
    #define BRIDGE_SRC_STORAGE_LISTED_H

    #include "bridge_cut.h"
    #include "storage_table.h"

static inline void place_table(storage_terms_t *s, uint32_t t)
{
    uint32_t k = s->matched;
    bool sorts = !BRIDGE_CUT(list_order);

    while (k && (s->list[k - 1] > t) & sorts) {
        s->list[k] = s->list[k - 1];
        s->pos[s->list[k]] = k + 1;
        k--;
    }
    s->list[k] = t;
    s->pos[t] = k + 1;
    s->matched++;
}

static inline void list_table(storage_t *r, uint32_t t)
{
    storage_terms_t *s;
    uint32_t i = 0;

    while (i < r->system_count) {
        s = r->systems[i];
        if (terms_read(r, s, t)) {
            s->filled += r->tables[t].filled;
            place_table(s, t);
            s->changed = true;
        }
        i++;
    }
}

static inline void take_out(storage_terms_t *s, uint32_t t)
{
    uint32_t at = s->pos[t];

    s->matched--;
    while (at <= s->matched) {
        s->list[at - 1] = s->list[at];
        s->pos[s->list[at]] = at;
        at++;
    }
    s->pos[t] = 0;
}

static inline void unlist_table(storage_t *r, uint32_t t)
{
    storage_terms_t *s;
    uint32_t i = 0;

    while (i < r->system_count) {
        s = r->systems[i];
        if (s->pos[t]) {
            s->filled -= r->tables[t].filled;
            take_out(s, t);
            s->changed = true;
        }
        i++;
    }
}

#endif
