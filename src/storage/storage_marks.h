/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_MARKS_H
    #define BRIDGE_SRC_STORAGE_MARKS_H

    #include <string.h>

    #include "storage_inside.h"
    #include "storage_mark_cells.h"
    #include "storage_page.h"

typedef struct {
    uint32_t id;
    uint32_t size;
    uint32_t last;
    bool toggle;
    uint8_t *cells;
    uint32_t *ticks;
} row_mark_column_t;

typedef struct row_mark {
    uint32_t rows;
    uint32_t count;
    uint32_t born;
    uint32_t last;
    uint64_t *set;
    uint64_t *who;
    uint32_t *ticks;
    row_mark_column_t *columns;
} row_mark_t;

typedef struct {
    row_mark_t *now;
    const row_mark_t *old;
    uint32_t tick;
    bool stamped;
    mark_source_t src;
} mark_pass_t;

static inline bool mark_is_kept(const storage_type_t *type)
{
    return (type->size || type->kept == BRIDGE_TOGGLE);
}

static inline uint64_t mark_align(uint64_t n)
{
    return ((n + 7u) & ~7ull);
}

static inline uint32_t mark_width(const row_mark_column_t *c)
{
    return (c->size + (uint32_t)c->toggle);
}

static inline bool get_run(const uint32_t *ticks, uint32_t rows,
    uint32_t since, uint32_t *at)
{
    while (at[0] < rows && !is_since(ticks[at[0]], since))
        at[0]++;
    at[1] = at[0];
    while (at[1] < rows && is_since(ticks[at[1]], since))
        at[1]++;
    return (at[0] < rows);
}

static inline uint32_t count_runs(const uint32_t *ticks, uint32_t rows,
    uint32_t since)
{
    uint32_t at[2] = {};
    uint32_t runs = 0;

    while (get_run(ticks, rows, since, at)) {
        runs++;
        at[0] = at[1];
    }
    return (runs);
}

row_mark_t *storage_mark_table(const storage_t *r, uint32_t t,
    const row_mark_t *old);

void storage_compare_marks(const storage_t *r, row_mark_t *now,
    const row_mark_t *old, uint32_t t);

#endif
