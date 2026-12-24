/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "region.h"

uint32_t region_get_held(const region_t *r)
{
    uint32_t held = r->used;

    for (uint32_t i = 0; i < r->count; i++)
        held -= r->gaps[i].len;
    return (held);
}
