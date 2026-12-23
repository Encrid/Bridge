/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi.h"

void abi_take_range(module_t *from, uint64_t len)
{
    while (len > from->arena_left && from->own_next < from->own_count) {
        from->arena_at = from->owned[from->own_next].at;
        from->arena_left = from->owned[from->own_next].len;
        from->own_next++;
    }
}
