/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_work.h"
#include "schema.h"

static bool is_before(const schema_name_t *a, const schema_name_t *b)
{
    int order = strcmp(a->name, b->name);

    BRIDGE_WORK();
    return (order < 0 || (!order && a->at < b->at));
}

static void sink(schema_name_t *names, uint32_t at, uint32_t count)
{
    schema_name_t kept = names[at];
    uint32_t child = 2 * at + 1;

    while (child < count) {
        if (child + 1 < count && is_before(&names[child], &names[child + 1]))
            child++;
        if (!is_before(&kept, &names[child]))
            break;
        names[at] = names[child];
        at = child;
        child = 2 * at + 1;
    }
    names[at] = kept;
}

void schema_sort_names(schema_name_t *names, uint32_t count)
{
    schema_name_t last;
    uint32_t i = count / 2;

    while (i) {
        i--;
        sink(names, i, count);
    }
    for (uint32_t left = count; left > 1; left--) {
        last = names[left - 1];
        names[left - 1] = names[0];
        names[0] = last;
        sink(names, 0, left - 1);
    }
}

uint32_t schema_find_name(const schema_name_t *names, uint32_t count,
    const char *name)
{
    uint32_t low = 0;
    uint32_t high = count;
    uint32_t mid;

    while (low < high) {
        BRIDGE_WORK();
        mid = low + (high - low) / 2;
        if (strcmp(names[mid].name, name) < 0)
            low = mid + 1;
        else
            high = mid;
    }
    if (low == count || strcmp(names[low].name, name))
        return (count);
    return (names[low].at);
}
