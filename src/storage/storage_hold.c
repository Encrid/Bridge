/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "storage_inside.h"

int storage_hold_runs(storage_t *r, uint32_t modules)
{
    module_t **heap = realloc(r->heap, (size_t)modules * sizeof(*r->heap));

    if (!heap)
        return (1);
    r->heap = heap;
    return (0);
}
