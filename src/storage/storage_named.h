/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_NAMED_H
    #define BRIDGE_SRC_STORAGE_NAMED_H

    #include "storage_table.h"

static inline void name_table(storage_t *r, uint32_t t)
{
    uint32_t i = hash_set(r, get_set(r, t));

    while (r->hash[i])
        i = (i + 1) & (r->hash_room - 1);
    r->hash[i] = t;
    r->tables[t].named = true;
}

static inline void move_home(storage_t *r, uint32_t k)
{
    uint32_t other = r->hash[k];
    uint32_t home = hash_set(r, get_set(r, other));

    r->hash[k] = 0;
    while (r->hash[home])
        home = (home + 1) & (r->hash_room - 1);
    r->hash[home] = other;
}

static inline void unname_table(storage_t *r, uint32_t t)
{
    uint32_t mask = r->hash_room - 1;
    uint32_t i = hash_set(r, get_set(r, t));
    uint32_t k;

    while (r->hash[i] != t)
        i = (i + 1) & mask;
    r->hash[i] = 0;
    k = (i + 1) & mask;
    while (r->hash[k]) {
        move_home(r, k);
        k = (k + 1) & mask;
    }
    r->tables[t].named = false;
}

#endif
