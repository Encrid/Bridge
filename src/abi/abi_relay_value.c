/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "abi_declare.h"
#include "abi_describe.h"
#include "abi_relay_host.h"
#include "bridge_cut.h"

static int check_value(relay_olds_t *o, const bridge_relay_t *r,
    const declared_type_t *c)
{
    const declared_type_t *was = &o->olds[0];

    if (!c)
        return (abi_refuse(o->m, "no type '%s' is in the world",
            was->name));
    if (!r->bytes || !r->out.at)
        return (abi_refuse(o->m, "it gives no %s", r->bytes ? "room"
            : "value"));
    if (r->len != was->size)
        return (abi_refuse(o->m, "the value has %u bytes, and '%s' had %u",
            r->len, was->name, was->size));
    if (r->out.len < c->size)
        return (abi_refuse(o->m, "a room of %llu bytes holds no value of "
            "'%s': it has %u", (unsigned long long)r->out.len, c->name,
            c->size));
    return (0);
}

static void apply_runs(const relaying_t *l, const bridge_relay_t *r,
    const declared_type_t *c)
{
    uint8_t *out = r->out.at;
    const uint8_t *in = r->bytes;
    bool cut = BRIDGE_CUT(relay_added_zero);

    memset(out, 0, (size_t)c->size * !cut);
    for (uint32_t i = 0; i < l->run_count; i++)
        memcpy(out + l->runs[i].to, in + l->runs[i].from, l->runs[i].len);
}

static int64_t give_lost(const relaying_t *l, const bridge_relay_t *r)
{
    if (r->lost.at && l->lost_len < r->lost.len) {
        memcpy(r->lost.at, l->lost, l->lost_len);
        ((char *)r->lost.at)[l->lost_len] = 0;
    }
    return ((int64_t)l->lost_len);
}

static int relay_struct(relaying_t *l, const bridge_relay_t *r,
    declared_type_t *was, const declared_type_t *c)
{
    relay_at_t at = { &was->s, &c->s, 0, 0, c->name };

    if (abi_relay_fields(l, &at))
        return (1);
    if (l->short_of)
        return (abi_refuse(l->m, "out of memory: there was none to work out "
            "how '%s' is laid out again", c->name));
    apply_runs(l, r, c);
    return (0);
}

int64_t abi_relay_value(relay_olds_t *o, const bridge_relay_t *r)
{
    declared_type_t *was = &o->olds[0];
    const declared_type_t *c = abi_find_listed(o->m->w, was->name,
        strlen(was->name));
    relaying_t l = { .m = o->m, .rows = 1, .bytes = r->bytes };
    int refused = check_value(o, r, c);

    if (!refused && (was->kind != BRIDGE_STRUCT || c->kind != BRIDGE_STRUCT))
        refused = abi_relay(o->m, was, c->kind, &c->s);
    else if (!refused)
        refused = relay_struct(&l, r, was, c);
    if (!refused && was->kind != BRIDGE_STRUCT)
        memcpy(r->out.at, r->bytes, c->size);
    free(l.runs);
    return (refused ? -1 : give_lost(&l, r));
}
