/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "abi_relay_host.h"
#include "bridge_inside.h"
#include "say.h"

static bool take_room(relay_olds_t *o)
{
    o->olds = calloc(o->count, sizeof(*o->olds));
    o->state = calloc(o->count, 1);
    o->names = calloc(o->count, sizeof(*o->names));
    return (o->olds && o->state && o->names);
}

static int64_t relay_now(bridge_world_t *w, const bridge_relay_t *r)
{
    module_t m = { .w = w };
    relay_olds_t o = { &m, r->was, r->was_count, nullptr, nullptr,
        nullptr };
    int64_t result = -1;

    if (!r->was || !r->was_count)
        (void)abi_refuse(&m, "it gives no description");
    else if (!take_room(&o))
        (void)abi_refuse(&m, "out of memory: there was none for the "
            "descriptions");
    else if (!abi_read_olds(&o))
        result = abi_relay_value(&o, r);
    if (m.refused)
        say_error(w, "no value relays: %s", m.why);
    if (o.olds)
        abi_free_olds(&o);
    free(o.olds);
    free(o.state);
    free(o.names);
    return (result);
}

int64_t bridge_relay(bridge_world_t *w, const bridge_relay_t *r)
{
    bool owner;
    int64_t result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner && r)
        result = relay_now(w, r);
    bridge_leave(w, owner);
    return (result);
}
