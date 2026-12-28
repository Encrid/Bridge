/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "rules_plan.h"
#include "rules_spoiled.h"

constexpr uint32_t MOST = 64;
constexpr uint32_t WORLDS = 24;
constexpr uint32_t KINDS = 6;

static const char ME[] = "shown:shown@0.1.0";
static const uint32_t KIND[KINDS] = { RULES_POS, RULES_MARK, RULES_LIT,
    RULES_LABEL, RULES_ZONE, RULES_NEAR };

static uint32_t keeps = 2;
static uint32_t room;
static uint32_t seen_full;

static void set(host_t *h)
{
    h->cfg.budget.columns = room;
    h->cfg.table_keep = keeps;
}

/* Tells if the world opens and its module runs. */
static bool open_with(rules_world_t *s, uint64_t seed, uint32_t columns)
{
    uint64_t id;

    room = columns;
    if (!rules_open_with(s, seed, 16, set)
        && !bridge_spawn(s->h.w, ME, &id, 1))
        return (true);
    if (s->h.w)
        (void)bridge_destroy(s->h.w);
    return (false);
}

/* The least columns with which the world opens, near enough. */
static uint32_t find_least(uint64_t seed)
{
    rules_world_t s;
    rules_try_t t = {};
    uint32_t low = 1 << 16;
    uint32_t high = 1 << 24;
    uint32_t mid;

    while (high - low > 256) {
        mid = low + (high - low) / 2u;
        if (open_with(&s, seed, mid)) {
            rules_close(&s, &t);
            high = mid;
        } else {
            low = mid;
        }
    }
    return (high);
}

/* Gives entities a type, or destroys them with none. False if refused. */
static bool change(rules_world_t *s, const uint64_t *ids, uint32_t n,
    uint32_t kind)
{
    static const uint64_t VALUE[32] = {};
    static bridge_edit_t e[MOST];
    const bool gone = kind == RULES_TYPES;
    const void *value = gone || kind == RULES_MARK ? nullptr : VALUE;

    for (uint32_t i = 0; i < n; i++)
        e[i] = (bridge_edit_t){ gone ? BRIDGE_EDIT_DESTROY
            : BRIDGE_EDIT_ATTACH, gone ? 0 : s->types[kind], ids[i], value };
    return (!bridge_write(s->h.w, ME, e, n));
}

/*
** Takes a type from each entity, so its sparse set has an empty table. The
** list of the tables leaves out an entity that has only that type.
*/
static void take_away(rules_world_t *s, uint32_t type)
{
    static bridge_table_row_t rows[MOST];
    static bridge_edit_t e[4 * MOST];
    const int tables = bridge_list_tables(s->h.w, rows, MOST);
    uint32_t n = 0;

    for (uint32_t i = 0; i < s->count && n < MOST; i++)
        e[n++] = (bridge_edit_t){ BRIDGE_EDIT_DETACH, type, s->ids[i],
            nullptr };
    for (int t = 0; t < tables; t++)
        for (uint32_t i = 0; i < rows[t].rows && n < 4 * MOST; i++)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_DETACH, type,
                rows[t].ids[i], nullptr };
    (void)bridge_write(s->h.w, ME, e, n);
}

/* The world takes its own image. */
static bool joins_itself(rules_world_t *s, rules_try_t *t)
{
    const rules_bytes_t image = rules_take(s->h.w, -1);
    const bool ok = rules_join(s, image, t);

    free(image.at);
    return (ok);
}

/*
** Each table of an archetype holds a row or is a kept one. The usage counts
** the live tables, and the list gives only the tables with rows and the kept.
*/
static bool counts_tables(const rules_world_t *s, rules_try_t *t,
    const char *when)
{
    bridge_table_row_t rows[MOST];
    bridge_budget_t used;
    const int listed = bridge_list_tables(s->h.w, rows, MOST);

    (void)bridge_usage(s->h.w, &used, nullptr);
    if ((int64_t)used.tables == listed)
        return (true);
    snprintf(t->why, sizeof(t->why), "%s, the world has %lld tables, and "
        "%d of them hold a row or are kept", when, (long long)used.tables,
        listed);
    return (false);
}

/* Counts the entities that have a type. */
static uint32_t count_type(const rules_world_t *s, const uint64_t *ids,
    uint32_t kind)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < MOST; i++)
        n += bridge_read_value(s->h.w, ids[i], s->types[kind],
            (bridge_buffer_t){}) % 3 != 0;
    return (n);
}

/*
** Leaves an empty table of a type, fills the columns with another type, or
** with each other one, then gives the first type to entities. The columns can
** hold 1 row more or none.
*/
static bool turn(rules_world_t *s, uint32_t kind, uint32_t other,
    rules_try_t *t)
{
    const uint32_t with = keeps % 2 ? KINDS : 1;
    uint64_t ids[2 * MOST + 4];

    if (bridge_spawn(s->h.w, ME, ids, 2 * MOST + 4)) {
        snprintf(t->why, sizeof(t->why), "a spawn is refused: %.300s",
            rules_last_say());
        return (false);
    }
    (void)change(s, ids + 2ull * MOST, 4, kind);
    (void)change(s, ids + 2ull * MOST, 4, RULES_TYPES);
    if (kind == RULES_NEAR)
        take_away(s, s->types[kind]);
    for (uint32_t i = 0; i < with; i++)
        if (KIND[(other + i) % KINDS] != kind)
            (void)change(s, ids + MOST, MOST - 8 * i, KIND[(other + i)
                % KINDS]);
    (void)change(s, ids, MOST, kind);
    seen_full += !count_type(s, ids, kind);
    return (counts_tables(s, t, "after a write with full columns")
        && joins_itself(s, t));
}

/*
** A write that finds no room in the columns leaves each table as it was: the
** empty table that it picked is a kept one again. So the unload of the type
** frees it: docs/extern/bridge.h.md, *The empty tables*.
*/
bool rules_full(rules_try_t *t)
{
    rules_world_t s;
    rules_rng_t r = { t->seed ^ 0x94d049bb133111ebull };
    static uint32_t least;
    bool ok = true;

    /* Only the first seed searches, so its records are others when alone. */
    if (!least)
        least = find_least(1);
    inputs_start();
    for (uint32_t i = 0; ok && i < WORLDS; i++) {
        keeps = 7 + rules_below(&r, 4);
        if (!open_with(&s, 1, least + 16u * rules_below(&r, 48)))
            continue;
        ok = turn(&s, KIND[i % KINDS], (i + 1u + i / KINDS % (KINDS - 1u))
            % KINDS, t);
        if (ok) {
            (void)bridge_unload(s.h.w, ME);
            rules_frame(&s);
            ok = counts_tables(&s, t, "after the unload");
        }
        rules_close(&s, t);
    }
    rules_need("a write with no room for a row", seen_full);
    return (ok);
}
