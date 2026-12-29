/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi.h"
#include "bridge_cut.h"

static int refuse_slice(module_t *m, const char *entry)
{
    const bridge_system_t *s = m->running;

    return (abi_refuse(m, "%s: '%s' splits, and the slices of a system run "
        "at once, so the order of the call would not be fixed", entry,
        s->name));
}

int abi_alloc_whole(void *ud, const uint64_t *a, uint64_t *r)
{
    module_t *m = ud;
    const bridge_system_t *s = m->running;

    if (s && s->slices)
        return (refuse_slice(m, "alloc"));
    return (abi_alloc(ud, a, r));
}

int abi_find_whole(void *ud, const uint64_t *a, uint64_t *r)
{
    module_t *m = ud;
    const bridge_system_t *s = m->running;

    if (s && s->slices && !BRIDGE_CUT(slice_find))
        return (refuse_slice(m, "find"));
    return (abi_find(ud, a, r));
}
