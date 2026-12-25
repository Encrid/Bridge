/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "abi_declare.h"
#include "abi_relay_host.h"
#include "bridge_claim.h"

static bool find_old(void *ctx, const char *bare, schema_named_t *named)
{
    relay_finding_t *f = ctx;
    relay_olds_t *o = f->o;
    size_t ns = (size_t)(strchr(f->name, ':') - f->name);
    declaring_t g = { .m = o->m };
    const declared_type_t *c = nullptr;
    char full[2 * NAME_MOST + 2];
    uint32_t i;

    snprintf(full, sizeof(full), "%.*s:%s", (int)ns, f->name, bare);
    i = abi_find_old_name(o, full);
    if (i < o->count && !abi_read_old(o, i))
        c = &o->olds[i];
    if (c)
        *named = (schema_named_t){ c->kind, c->size, c->align, (void *)c };
    if (c && o->state[i] - 1u > f->deep)
        f->deep = o->state[i] - 1u;
    if (c || o->m->refused)
        return (c != nullptr);
    memcpy(g.name, f->name, ns);
    return (abi_find_type(&g, bare, named));
}

static int check_levels(const relay_olds_t *o, uint32_t levels, bool cut)
{
    if ((levels <= RELAY_LEVELS) | cut)
        return (0);
    return (abi_refuse(o->m, "the descriptions hold one another more than "
        "%u deep", RELAY_LEVELS));
}

static int parse_old(relay_olds_t *o, uint32_t i)
{
    declared_type_t *c = &o->olds[i];
    relay_finding_t f = { o, c->name, 0 };
    char why[200];
    schema_source_t source = { c->kind, c->desc, find_old, &f, why,
        sizeof(why), true };

    c->s.align = c->align;
    if (c->kind != BRIDGE_TAG && schema_parse(&source, &c->s))
        return (abi_refuse(o->m, "type '%s': its descriptor %s", c->name,
            why));
    if (c->s.size != c->size || c->s.align != c->align)
        return (abi_refuse(o->m, "type '%s' is %u bytes aligned to %u, and "
            "its descriptor makes it %u aligned to %u", c->name, c->size,
            c->align, c->s.size, c->s.align));
    o->state[i] = (uint8_t)(f.deep + 2);
    return (check_levels(o, f.deep + 1, BRIDGE_CUT(relay_height)));
}

int abi_read_old(relay_olds_t *o, uint32_t i)
{
    int refused;

    if (o->state[i])
        return (o->state[i] == 1 ? abi_refuse(o->m, "type '%s' holds "
            "itself", o->olds[i].name) : 0);
    BRIDGE_CLAIM(o->level <= RELAY_LEVELS);
    if (check_levels(o, o->level + 1, BRIDGE_CUT(relay_levels)))
        return (1);
    o->state[i] = 1;
    o->level++;
    refused = parse_old(o, i);
    o->level--;
    return (refused);
}
