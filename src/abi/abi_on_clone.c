/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_declare.h"

static const char *const ON_CLONE_NAMES[] = {
    "",
    "BRIDGE_ON_CLONE_COPY",
    "BRIDGE_ON_CLONE_SKIP"
};

int abi_check_on_clone(const declaring_t *g)
{
    if (g->d.on_clone >= BRIDGE_ON_CLONE_COPY
        && g->d.on_clone <= BRIDGE_ON_CLONE_SKIP)
        return (0);
    if (g->d.on_clone > BRIDGE_ON_CLONE_SKIP)
        return (abi_refuse(g->m, "type '%s': on_clone is %u, which is no "
            "value of enum bridge_on_clone", g->name,
            (unsigned)g->d.on_clone));
    return (abi_refuse(g->m, "type '%s': on_clone is unset", g->name));
}

int abi_check_same_on_clone(const declaring_t *g)
{
    if (g->d.on_clone == g->c->on_clone)
        return (0);
    return (abi_refuse(g->m, "type '%s' states on_clone %s here, and it "
        "was declared with %s", g->name, ON_CLONE_NAMES[g->d.on_clone],
        ON_CLONE_NAMES[g->c->on_clone]));
}
