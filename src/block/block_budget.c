/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "block.h"

static int is_unset(bridge_world_t *w, const char *key, uint64_t value)
{
    if (value)
        return (0);
    say_error(w, "[budget] %s is unset", key);
    return (1);
}

static int is_miscounted(bridge_world_t *w, const char *key, int64_t value)
{
    if (value == BRIDGE_NONE || (value > 0 && value <= UINT32_MAX))
        return (0);
    if (!value) {
        say_error(w, "[budget] %s is unset", key);
        return (1);
    }
    say_error(w, "[budget] %s is %lld, which is neither a count nor none",
        key, (long long)value);
    return (1);
}

static int has_unset(bridge_world_t *w, const bridge_budget_t *budget)
{
    if (is_unset(w, "entities", budget->entities))
        return (1);
    if (is_unset(w, "persistent", budget->persistent))
        return (1);
    if (is_unset(w, "columns", budget->columns))
        return (1);
    if (is_unset(w, "modules", budget->modules))
        return (1);
    if (is_unset(w, "tables", budget->tables))
        return (1);
    if (is_unset(w, "types", budget->types))
        return (1);
    if (is_unset(w, "systems", budget->systems))
        return (1);
    return (is_unset(w, "terms", budget->terms));
}

static int is_short_heap(bridge_world_t *w, int64_t heap)
{
    if (heap == BRIDGE_NONE || heap >= HEAP_STEP)
        return (0);
    say_error(w, "[budget] heap is %lld, which is less than a block of %u "
        "bytes", (long long)heap, HEAP_STEP);
    return (1);
}

int block_check_budget(bridge_world_t *w, const bridge_budget_t *budget)
{
    if (has_unset(w, budget))
        return (1);
    if (is_miscounted(w, "sparse_sets", budget->sparse_sets))
        return (1);
    if (is_miscounted(w, "direct_indexed", budget->direct_indexed))
        return (1);
    if (is_miscounted(w, "references", budget->references))
        return (1);
    if (is_miscounted(w, "heap", budget->heap)
        || is_short_heap(w, budget->heap))
        return (1);
    if (is_miscounted(w, "messages", budget->messages))
        return (1);
    return (block_check_counts(w, budget));
}
