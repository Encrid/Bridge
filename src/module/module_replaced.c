/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "module.h"

void module_drop_replaced(bridge_world_t *w)
{
    declared_type_t *c;
    uint32_t i = 0;

    while (i < w->type_count && !BRIDGE_CUT(replaced_stays)) {
        c = w->types[i];
        i++;
        if (!c->superseded || c->declarers || c->users)
            continue;
        module_delete_type(w, c, !BRIDGE_CUT(replaced_rows));
        i = 0;
    }
}
