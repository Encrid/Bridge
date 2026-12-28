/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <inttypes.h>
#include <stdio.h>

#include "rules_deployed.h"

static void break_abi(deployed_t *d)
{
    d->h.cfg.abi = rules_below(&d->r, 2) ? BRIDGE_HOST_ABI + 1 : 0;
    if (d->h.cfg.abi)
        deployed_say(d, "the host is of host ABI %u, and this is %u",
            d->h.cfg.abi, (uint32_t)BRIDGE_HOST_ABI);
    else
        deployed_say(d, "abi is unset");
}

static void unset_key(deployed_t *d)
{
    bridge_config_t *c = &d->h.cfg;
    uint32_t *const at[6] = { &c->threads, &c->observer_passes,
        &c->table_growth, &c->table_hash_fill, &c->table_retry,
        &c->table_keep };
    static const char *const NAMES[6] = { "threads", "observer_passes",
        "table_growth", "table_hash_fill", "table_retry", "table_keep" };
    const uint32_t k = rules_below(&d->r, 7);

    if (k == 6)
        c->stack = 0;
    else
        *at[k] = 0;
    deployed_say(d, "%s is unset", k == 6 ? "stack" : NAMES[k]);
}

static void break_flag(deployed_t *d)
{
    bridge_config_t *c = &d->h.cfg;
    enum bridge_flag *const at[3] = { &c->profile, &c->validate,
        &c->track_changes };
    static const char *const NAMES[3] = { "profile", "validate",
        "track_changes" };
    const uint32_t k = rules_below(&d->r, 3);
    const uint8_t v = rules_below(&d->r, 2) ? 0 : (uint8_t)(3
        + rules_below(&d->r, 253));

    *at[k] = (enum bridge_flag)v;
    if (v)
        deployed_say(d, "%s is %u, which is neither BRIDGE_TRUE nor "
            "BRIDGE_FALSE", NAMES[k], v);
    else
        deployed_say(d, "%s is unset", NAMES[k]);
}

static void break_percent(deployed_t *d)
{
    bridge_config_t *c = &d->h.cfg;

    if (rules_below(&d->r, 3) == 0) {
        c->table_growth = 1 + rules_below(&d->r, 99);
        deployed_say(d, "table_growth is %u, which is less than 100",
            c->table_growth);
    } else if (rules_below(&d->r, 2)) {
        c->table_hash_fill = 100 + rules_below(&d->r, 2);
        deployed_say(d, "table_hash_fill is %u, which is not 1 to 99",
            c->table_hash_fill);
    } else {
        c->table_retry = 100 + rules_below(&d->r, 2);
        deployed_say(d, "table_retry is %u, which is not 1 to 99",
            c->table_retry);
    }
}

static void break_time(deployed_t *d)
{
    static const int32_t GAPS[4] = { 0, -1, -3, INT32_MIN };
    const uint32_t k = rules_below(&d->r, 5);

    if (k == 4) {
        d->h.cfg.clock_ud = d;
        deployed_say(d, "clock_ud is set, but clock is null");
        return;
    }
    d->h.cfg.failure_gap = GAPS[k];
    if (k)
        deployed_say(d, "failure_gap is %d, which is neither a time nor "
            "BRIDGE_NONE", GAPS[k]);
    else
        deployed_say(d, "failure_gap is unset");
}

/* The faults of the numbers and the flags outside of the budget. */
uint32_t deployed_key_faults(const deployed_fault_fn_t **faults)
{
    static const deployed_fault_fn_t FAULTS[] = { break_abi, unset_key,
        break_flag, break_percent, break_time };

    *faults = FAULTS;
    return (sizeof(FAULTS) / sizeof(*FAULTS));
}

static void unset_budget(deployed_t *d)
{
    bridge_budget_t *b = &d->h.cfg.budget;
    uint64_t *const longs[3] = { &b->entities, &b->persistent, &b->columns };
    uint32_t *const words[5] = { &b->tables, &b->types, &b->systems,
        &b->terms, &b->modules };
    static const char *const NAMES[8] = { "entities", "persistent",
        "columns", "tables", "types", "systems", "terms", "modules" };
    const uint32_t k = rules_below(&d->r, 8);

    if (k < 3)
        *longs[k] = 0;
    else
        *words[k - 3] = 0;
    d->h.cfg.range_count = 0;
    deployed_say(d, "[budget] %s is unset", NAMES[k]);
}

static void miscount(deployed_t *d)
{
    static const int64_t VALUES[5] = { 0, -1, -3, INT64_C(1) << 32,
        INT64_MIN };
    static const char *const NAMES[5] = { "sparse_sets", "direct_indexed",
        "references", "heap", "messages" };
    bridge_budget_t *b = &d->h.cfg.budget;
    int64_t *const at[5] = { &b->sparse_sets, &b->direct_indexed,
        &b->references, &b->heap, &b->messages };
    const uint32_t k = rules_below(&d->r, 5);
    const int64_t v = VALUES[rules_below(&d->r, 5)];

    *at[k] = v;
    if (v)
        deployed_say(d, "[budget] %s is %" PRId64 ", which is neither a "
            "count nor none", NAMES[k], v);
    else
        deployed_say(d, "[budget] %s is unset", NAMES[k]);
}

static void shorten_heap(deployed_t *d)
{
    d->h.cfg.budget.heap = 1 + rules_below(&d->r, 15);
    deployed_say(d, "[budget] heap is %" PRId64 ", which is less than a "
        "block of 16 bytes", d->h.cfg.budget.heap);
}

static void pass_offset(deployed_t *d)
{
    bridge_budget_t *b = &d->h.cfg.budget;
    uint64_t *const at[3] = { &b->entities, &b->persistent, &b->columns };
    static const char *const NAMES[3] = { "entities", "persistent",
        "columns" };
    const uint32_t k = rules_below(&d->r, 3);

    *at[k] = (UINT64_C(1) << 32) + rules_below(&d->r, 2);
    d->h.cfg.range_count = 0;
    deployed_say(d, "[budget] %s of %" PRIu64 " is more than an offset of 32 "
        "bits can reach", NAMES[k], *at[k]);
}

/* The most types, whose row of 4 bytes for each has less than 4 GiB. */
constexpr uint32_t TYPES_MOST = (1u << 30) - 64;

/* The types are past the most by 1 to 64, or as many as 32 bits hold. */
static void pass_types(deployed_t *d)
{
    bridge_budget_t *b = &d->h.cfg.budget;

    b->types = TYPES_MOST + 1 + rules_below(&d->r, 64);
    b->types = rules_below(&d->r, 2) ? b->types : UINT32_MAX - b->types % 64;
    deployed_say(d, "[budget] types of %u, rounded up to a multiple of 64, "
        "with four bytes for each, is more than a count of 32 bits holds",
        b->types);
}

/* The counts of types, of references and of tables, 1 past their limits. */
static void pass_counts(deployed_t *d)
{
    bridge_budget_t *b = &d->h.cfg.budget;
    const uint64_t fill = d->h.cfg.table_hash_fill;
    const uint64_t most = (UINT64_C(1) << 31) * fill / 100;
    const uint64_t sets = b->sparse_sets == BRIDGE_NONE ? 0
        : (uint64_t)b->sparse_sets;
    const uint64_t last = UINT32_MAX - 2ull * b->types;
    const uint32_t turn = rules_below(&d->r, 5);

    if (turn == 0) {
        pass_types(d);
    } else if (turn == 1) {
        b->references = UINT32_MAX;
        deployed_say(d, "[budget] references of 4294967295, with the entry 0, "
            "is more than a count of 32 bits holds");
    } else if (turn == 2) {
        b->tables = (uint32_t)(last - sets);
        deployed_say(d, "[budget] tables, sparse_sets and 2 times types come to "
            "4294967296, which is more than a count of 32 bits holds");
    } else {
        b->tables = (uint32_t)((turn == 3 ? most : last - 1) - sets);
        deployed_say(d, "[budget] tables and sparse_sets come to %" PRIu64
            " table ids, and a table_hash_fill of %" PRIu64 " holds at most "
            "%" PRIu64, turn == 3 ? most + 1 : last, fill, most);
    }
}

/*
** The tables or the sparse sets are at their limit, and not past it. With the
** tables, the types and the references are too. So the refusal is that of the
** memory, which they make too long.
*/
static void reach_limits(deployed_t *d)
{
    bridge_budget_t *b = &d->h.cfg.budget;

    d->h.cfg.table_hash_fill = 50 + rules_below(&d->r, 50);
    b->sparse_sets = rules_below(&d->r, 9);
    if (rules_below(&d->r, 2)) {
        b->sparse_sets = (int64_t)(UINT32_MAX / (4 * b->entities));
    } else if (rules_below(&d->r, 2)) {
        b->direct_indexed = UINT32_MAX / (b->entities / 8 + 8);
        b->columns = UINT32_MAX;
    } else {
        b->tables = (uint32_t)((UINT64_C(1) << 31)
            * d->h.cfg.table_hash_fill / 100 - (uint64_t)b->sparse_sets - 1);
        b->types = TYPES_MOST;
        b->references = UINT32_MAX - 1;
    }
    b->sparse_sets = b->sparse_sets ? b->sparse_sets : BRIDGE_NONE;
    deployed_say(d, "[budget] cannot be satisfied: the shared memory would "
        "be ");
}

/* The least count that is too many for the ids, or the most that is a count. */
static void pass_sets(deployed_t *d)
{
    bridge_budget_t *b = &d->h.cfg.budget;
    const uint64_t n = b->entities;
    const bool sparse = rules_below(&d->r, 2) != 0;
    const uint64_t most = UINT32_MAX / (sparse ? 4 * n : n / 8 + 8);
    const uint64_t past = !sparse && rules_below(&d->r, 2) ? UINT32_MAX
        : most + 1;

    d->h.cfg.table_hash_fill = 99;
    *(sparse ? &b->sparse_sets : &b->direct_indexed) = (int64_t)past;
    deployed_say(d, "[budget] cannot be satisfied: %s of %" PRIu64 ", with "
        "%s for each of %" PRIu64 " entities, is more than an offset of 32 "
        "bits can reach", sparse ? "sparse_sets" : "direct_indexed",
        past, sparse ? "four bytes" : "a bit", n);
}

/* The columns alone are 1 byte too long, with the parts before them. */
static void pass_memory(deployed_t *d)
{
    d->h.cfg.budget.columns = UINT32_MAX;
    deployed_say(d, "[budget] cannot be satisfied: the shared memory would "
        "be ");
}

uint32_t deployed_budget_faults(const deployed_fault_fn_t **faults)
{
    static const deployed_fault_fn_t FAULTS[] = { unset_budget, miscount,
        shorten_heap, pass_offset, pass_counts, reach_limits, pass_sets,
        pass_memory };

    *faults = FAULTS;
    return (sizeof(FAULTS) / sizeof(*FAULTS));
}
