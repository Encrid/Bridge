/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi.h"
#include "bridge_cut.h"
#include "reload.h"

void reload_note_types(reloading_t *first)
{
    first->types_from = first->w->type_count;
}

static int check_member(const reloading_t *reloads, uint32_t i)
{
    module_t *n = reloads[i].n;

    for (uint32_t j = 0; j < n->declared_count; j++)
        if (reload_moves_here(reloads, i, j)
            && abi_check_rows(n, n->declared[j]))
            return (1);
    abi_count_losses(n);
    return (0);
}

int reload_blame_end(reloading_t *r, const char *why)
{
    return (module_fail(&r->err, "after the changes of its shutdown, %s",
        why));
}

int reload_check_ended(reloading_t *reloads, uint32_t count)
{
    uint32_t i = 0;

    while (i < count && (BRIDGE_CUT(reload_unchecked)
        || !check_member(reloads, i)))
        i++;
    if (i == count)
        return (0);
    return (reload_blame_end(reloads, reloads[i].n->why));
}
