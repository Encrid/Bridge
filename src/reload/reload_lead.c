/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "reload.h"

static bool is_of(const module_t *m, const module_t *o, uint32_t i)
{
    const declared_type_t *c = m->declared[i];
    bool of = false;

    if (!m->policy[i])
        return (abi_declares(o, c));
    for (uint32_t k = 0; k < c->dep_count; k++)
        of |= abi_declares(o, c->deps[k]) && !abi_declares(m, c->deps[k]);
    return (of && !BRIDGE_CUT(reload_group_field));
}

static bool waits_for(const module_t *m, const module_t *o)
{
    uint32_t end = m->declared_count + m->asked_count;
    uint32_t i = 0;

    while (i < end && !is_of(m, o, i))
        i++;
    return (i < end && !BRIDGE_CUT(reload_group_finder));
}

static bool waits(const reloading_t *reloads, uint32_t count, uint32_t j)
{
    uint32_t k = 0;

    while (k < count && !waits_for(reloads[j].old, reloads[k].old))
        k++;
    return (k < count);
}

void reload_lead(reloading_t *reloads, uint32_t count)
{
    reloading_t r;
    uint32_t j;

    for (uint32_t i = 0; i < count; i++) {
        j = 0;
        while (j < count - i && waits(reloads + i, count - i, j))
            j++;
        j = j < count - i ? i + j : i;
        r = reloads[j];
        memmove(&reloads[i + 1], &reloads[i], (j - i) * sizeof(r));
        reloads[i] = r;
    }
}
