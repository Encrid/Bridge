/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "bridge_cut.h"
#include "storage_inside.h"

int storage_hold_runs(storage_t *r, size_t modules)
{
    size_t n = modules - (modules & ~(size_t)UINT32_MAX)
        * BRIDGE_CUT(runs_narrow);
    module_t **heap = realloc(r->heap, n * sizeof(*r->heap));

    if (!heap)
        return (1);
    r->heap = heap;
    return (0);
}
