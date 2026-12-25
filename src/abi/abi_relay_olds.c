/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "abi_declare.h"
#include "abi_relay_host.h"

static int read_name(relay_olds_t *o, uint32_t i)
{
    const bridge_buffer_t *b = &o->was[i];
    bridge_description_t h;
    const bridge_declared_t *d = &h.declaration;

    if (abi_read_sized(o->m, b, i, &h))
        return (1);
    if (!abi_is_described(b, d))
        return (abi_refuse(o->m, "description %u is not one that "
            "bridge_describe wrote", i));
    o->olds[i] = (declared_type_t){ .kind = d->kind, .size = d->size,
        .align = d->align, .desc_len = d->desc_len,
        .name = calloc(1, (size_t)d->name_len + d->desc_len + 2) };
    if (!o->olds[i].name)
        return (abi_refuse(o->m, "out of memory: there was none for the "
            "name of description %u", i));
    memcpy(o->olds[i].name, (const char *)b->at + d->name, d->name_len);
    o->olds[i].desc = o->olds[i].name + d->name_len + 1;
    memcpy(o->olds[i].desc, (const char *)b->at + d->desc, d->desc_len);
    return (0);
}

int abi_read_olds(relay_olds_t *o)
{
    uint32_t i = 0;

    while (i < o->count && !read_name(o, i))
        i++;
    if (i < o->count)
        return (1);
    abi_sort_olds(o);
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
