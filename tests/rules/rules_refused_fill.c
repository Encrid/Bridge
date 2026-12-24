/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_plan.h"
#include "rules_refused.h"

static const char A_ID[] = "a:a@0.1.0";
static const char B_ID[] = "b:b@0.1.0";
static const char *const NAMES[8] = { "a:Lit", "a:Bag", "b:Lit", "b:Bag",
    "b:Row", "shown:Pos", "shown:Mark", "shown:Lit" };
static const char *const OWNERS[3] = { A_ID, B_ID, REFUSED_ME };
static const uint32_t FROM[4] = { 0, 2, 5, 8 };

/* Attaches the types of a set to an entity, each as the module that owns it. */
static bool write_set(refused_t *x, uint64_t id, uint32_t set)
{
    bridge_edit_t e[8];
    bool ok = true;
    uint32_t n;

    for (uint32_t k = 0; k < 3; k++) {
        n = 0;
        for (uint32_t i = FROM[k]; i < FROM[k + 1]; i++)
            if (set >> i & 1)
                e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                    plan_find_type(x->s.h.w, NAMES[i]), id, nullptr };
        ok = (!n || !bridge_write(x->s.h.w, OWNERS[k], e, n)) && ok;
    }
    return (ok);
}

/* Gives a set of the types of a to new entities, all in 1 write. */
static bool put_rows(refused_t *x, uint32_t rows, const char *const *names,
    uint32_t count)
{
    static bridge_edit_t e[1024];
    uint64_t ids[8];
    uint32_t n = 0;

    for (uint32_t i = 0; i < rows; i++) {
        if (i % 8 == 0 && bridge_spawn(x->s.h.w, A_ID, ids, 8))
            return (false);
        for (uint32_t k = 0; k < count; k++)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                plan_find_type(x->s.h.w, names[k]), ids[i % 8], nullptr };
    }
    return (!bridge_write(x->s.h.w, A_ID, e, n));
}

/*
** Makes the rows of the trial reload-apart. Without a:Row, the rows of the
** third table go to the first one, which grows and leaves its block. Then
** those of the last table go to the second one, which grows into that block.
** The 8 rows more give each of the 2 tables its longer block now, so the
** first one has another block behind it, and cannot grow where it is.
*/
bool refused_fill(refused_t *x)
{
    static const char *const SETS[4][3] = { { "a:Lit", "a:Bag" },
        { "a:Lit" }, { "a:Lit", "a:Bag", "a:Row" },
        { "a:Lit", "a:Row" } };

    return (!bridge_spawn(x->s.h.w, A_ID, x->own, 4)
        && put_rows(x, 104, SETS[0], 2) && put_rows(x, 8, SETS[0], 2)
        && put_rows(x, 160, SETS[1], 1) && put_rows(x, 8, SETS[1], 1)
        && put_rows(x, 96, SETS[2], 3) && put_rows(x, 96, SETS[3], 2));
}

uint32_t refused_count_rows(refused_t *x)
{
    static bridge_table_row_t rows[REFUSED_TABLES + 64];
    int all = bridge_list_tables(x->s.h.w, rows, REFUSED_TABLES + 64);
    uint32_t n = 0;

    for (int i = 0; i < all && i < (int)REFUSED_TABLES + 64; i++)
        n += rows[i].rows;
    return (n);
}

static uint32_t count_tables(refused_t *x, bool kept)
{
    static bridge_table_row_t rows[REFUSED_TABLES + 64];
    int all = bridge_list_tables(x->s.h.w, rows, REFUSED_TABLES + 64);
    uint32_t n = 0;

    for (int i = 0; i < all && i < (int)REFUSED_TABLES + 64; i++)
        n += (rows[i].kept != 0) == kept;
    return (n);
}

/* The set of the row that moves, less a:Row. No other entity has it. */
constexpr uint32_t MOVES_TO = 1u << 4 | 1u << 7;
/* The set of the table that goes empty. A system writes its shown:Pos. */
constexpr uint32_t EMPTIES = 1u << 0 | 1u << 5;

static bool is_full_trial(const refused_t *x)
{
    return (x->k && !strcmp(x->k->name, "reload-tables"));
}

/*
** Gives whether each table is taken, and 1 or more of them have no row. If
** not, the text that the trial shows gives the 2 counts.
*/
bool refused_is_full(refused_t *x)
{
    const uint32_t kept = count_tables(x, true);
    const uint32_t used = count_tables(x, false);
    char was[200];

    if (kept && kept + used == REFUSED_TABLES)
        return (true);
    snprintf(was, sizeof(was), "%s", x->heard);
    snprintf(x->heard, sizeof(x->heard), "%u tables have rows, and %u have "
        "none, after %u sets: %s", used, kept, x->full_count, was);
    return (false);
}

/* Spawns as the first module that writes a type of the set. */
static uint64_t take_full(refused_t *x, uint32_t set)
{
    uint64_t *id = &x->full[x->full_count++];
    uint32_t k = 0;

    while (!(set & ((1u << FROM[k + 1]) - 1u)))
        k++;
    (void)bridge_spawn(x->s.h.w, OWNERS[k], id, 1);
    return (*id);
}

/*
** For the trial reload-tables, fills [budget] tables with tables that have
** rows. Then 1 of them goes empty, and a frame gives it the stamp of a
** system. A row of 1 more entity needs a table that no entity has yet, so
** the reload frees the empty one. The twin does the same.
*/
void refused_before(refused_t *x)
{
    bridge_edit_t gone = { BRIDGE_EDIT_DESTROY, 0, 0, nullptr };
    bridge_edit_t row = { BRIDGE_EDIT_ATTACH, 0, 0, nullptr };
    uint64_t id;

    x->full_count = 0;
    if (!is_full_trial(x))
        return;
    row.type = plan_find_type(x->s.h.w, "a:Row");
    row.id = take_full(x, 1);
    (void)bridge_write(x->s.h.w, A_ID, &row, 1);
    (void)write_set(x, row.id, MOVES_TO);
    for (uint32_t set = 1; set < 256
        && count_tables(x, false) < REFUSED_TABLES; set++) {
        if (set == MOVES_TO)
            continue;
        id = take_full(x, set);
        (void)write_set(x, id, set);
        gone.id = set == EMPTIES ? id : gone.id;
    }
    (void)bridge_write(x->s.h.w, A_ID, &gone, 1);
    rules_frame(&x->s);
}

/* Destroys the entities that filled the tables. */
void refused_after(refused_t *x)
{
    static bridge_edit_t e[REFUSED_FULL];

    for (uint32_t i = 0; i < x->full_count; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, x->full[i], nullptr };
    if (x->full_count)
        (void)bridge_write(x->s.h.w, A_ID, e, x->full_count);
}
