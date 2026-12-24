/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi.h"
#include "bridge_cut.h"

void abi_take_range(module_t *from, uint64_t len)
{
    uint8_t *shared = from->w->shared;
    uint32_t i = from->own_next;
    bool moves = BRIDGE_CUT(alloc_moves);
    bool clears = !BRIDGE_CUT(range_zero);

    while (i < from->own_count && (from->owned[i].len < len) & !moves)
        i++;
    if (len <= from->arena_left || i == from->own_count)
        return;
    memset(shared + from->arena_at, 0, from->arena_left * clears);
    while (from->own_next < i) {
        memset(shared + from->owned[from->own_next].at, 0,
            from->owned[from->own_next].len * clears);
        from->own_next++;
    }
    from->arena_at = from->owned[i].at;
    from->arena_left = from->owned[i].len;
    from->own_next++;
}
