/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "abi_declare.h"
#include "abi_relay_host.h"

static int read_name(relay_olds_t *o, uint32_t i)
{
    const bridge_buffer_t *b = &o->was[i];
    bridge_declaration_t d;

    if (!b->at || b->len < sizeof(bridge_description_t))
        return (abi_refuse(o->m, "description %u is shorter than a "
            "description", i));
    memcpy(&d, b->at, sizeof(d));
    if (!abi_is_described(b, &d))
        return (abi_refuse(o->m, "description %u is not one that "
            "bridge_describe wrote", i));
    o->olds[i] = (declared_type_t){ .kind = d.kind, .size = d.size,
        .align = d.align, .desc_len = d.desc_len,
        .name = calloc(1, (size_t)d.name_len + d.desc_len + 2) };
    if (!o->olds[i].name)
        return (abi_refuse(o->m, "out of memory: there was none for the "
            "name of description %u", i));
    memcpy(o->olds[i].name, (const char *)b->at + d.name, d.name_len);
    o->olds[i].desc = o->olds[i].name + d.name_len + 1;
    memcpy(o->olds[i].desc, (const char *)b->at + d.desc, d.desc_len);
    return (0);
}

static bool find_old(void *ctx, const char *bare, schema_named_t *named)
{
    const relay_finding_t *f = ctx;
    relay_olds_t *o = f->o;
    size_t ns = (size_t)(strchr(f->name, ':') - f->name);
    declaring_t g = { .m = o->m };
    const declared_type_t *c = nullptr;

    for (uint32_t i = 0; i < o->count && !c; i++)
        if (!strncmp(o->olds[i].name, f->name, ns + 1)
            && !strcmp(o->olds[i].name + ns + 1, bare))
            c = abi_read_old(o, i) ? nullptr : &o->olds[i];
    if (c)
        *named = (schema_named_t){ c->kind, c->size, c->align, (void *)c };
    if (c || o->m->refused)
        return (c != nullptr);
    memcpy(g.name, f->name, ns);
    return (abi_find_type(&g, bare, named));
}

int abi_read_old(relay_olds_t *o, uint32_t i)
{
    declared_type_t *c = &o->olds[i];
    relay_finding_t f = { o, c->name };
    char why[200];
    schema_source_t source = { c->kind, c->desc, find_old, &f, why,
        sizeof(why) };

    if (o->state[i])
        return (o->state[i] == 1 ? abi_refuse(o->m, "type '%s' holds "
            "itself", c->name) : 0);
    o->state[i] = 1;
    c->s.align = c->align;
    if (c->kind != BRIDGE_TAG && schema_parse(&source, &c->s))
        return (abi_refuse(o->m, "type '%s': its descriptor %s", c->name,
            why));
    o->state[i] = 2;
    if (c->s.size == c->size && c->s.align == c->align)
        return (0);
    return (abi_refuse(o->m, "type '%s' is %u bytes aligned to %u, and its "
        "descriptor makes it %u aligned to %u", c->name, c->size, c->align,
        c->s.size, c->s.align));
}

int abi_read_olds(relay_olds_t *o)
{
    uint32_t i = 0;

    while (i < o->count && !read_name(o, i))
        i++;
    if (i < o->count)
        return (1);
    for (i = 0; i < o->count; i++)
        if (abi_read_old(o, i))
            return (1);
    return (0);
}

void abi_free_olds(relay_olds_t *o)
{
    for (uint32_t i = 0; i < o->count; i++) {
        free(o->olds[i].name);
        schema_free(&o->olds[i].s);
    }
}
