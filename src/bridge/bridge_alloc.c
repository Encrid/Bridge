/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_inside.h"
#include "say.h"

static int64_t alloc_now(bridge_world_t *w, const char *identity,
    const void *bytes, uint32_t len)
{
    module_t *m = bridge_find_writer(w, identity);
    uint64_t a[1] = { len };
    uint64_t r[1] = {};

    if (!m)
        return (-1);
    if (len && !bytes) {
        say_error(w, "module '%s' allocates nothing: it gives no bytes",
            identity);
        return (-1);
    }
    if (abi_alloc(m, a, r)) {
        say_error(w, "module '%s' allocates nothing: %s", identity, m->why);
        return (-1);
    }
    if (len)
        memcpy(w->shared + r[0], bytes, len);
    return ((int64_t)r[0]);
}

int64_t bridge_alloc(bridge_world_t *w, const char *identity,
    const void *bytes, uint32_t len)
{
    bool owner;
    int64_t result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner)
        result = alloc_now(w, identity, bytes, len);
    bridge_leave(w, owner);
    return (result);
}
