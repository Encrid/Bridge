/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_describe.h"
#include "abi_entry.h"

int abi_read_lookup(describing_t *d, uint64_t at, const char *entry)
{
    module_t *m = d->m;
    bridge_lookup_t *l = &d->l;
    const void *stated = get_scratch(m, at, sizeof(*l));

    if (!stated)
        return (abi_refuse(m, "%s: what it states lies outside the scratch "
            "arena", entry));
    memcpy(l, stated, sizeof(*l));
    if (l->name_len && abi_check_name(m, entry, nullptr, l->name_len))
        return (1);
    if (l->name_len && !get_scratch(m, l->name, l->name_len))
        return (abi_refuse(m, "%s: its name lies outside the scratch arena",
            entry));
    return (0);
}

static int check_room(describing_t *d)
{
    module_t *m = d->m;
    const bridge_lookup_t *l = &d->l;

    if (!get_scratch(m, l->out, l->out_len))
        return (abi_refuse(m, "describe: its room lies outside the scratch "
            "arena"));
    if (l->out % 8)
        return (abi_refuse(m, "describe: its room is not at a multiple of 8"));
    return (0);
}

const declared_type_t *abi_find_described(const describing_t *d)
{
    const bridge_world_t *w = d->m->w;
    const bridge_lookup_t *l = &d->l;
    const char *text;
    char name[NAME_MOST + 1];

    if (!l->name_len)
        return (l->index < w->listed_count ? w->listed[l->index] : nullptr);
    text = (const char *)d->m->priv + l->name;
    if (memchr(text, 0, l->name_len))
        return (nullptr);
    memcpy(name, text, l->name_len);
    name[l->name_len] = 0;
    return (abi_find_listed(w, name));
}

int abi_describe(void *ud, const uint64_t *at, uint64_t *r)
{
    describing_t d = { .m = ud };
    uint64_t size;

    if (abi_read_lookup(&d, at[0], "describe") || check_room(&d))
        return (1);
    d.c = abi_find_described(&d);
    r[0] = 0;
    if (!d.c)
        return (0);
    size = abi_measure_description(d.c);
    r[0] = size;
    if (size > d.l.out_len)
        return (0);
    d.base = d.m->priv;
    d.constants = d.l.out + (uint32_t)abi_get_constants_at(&d.c->s);
    abi_write_description(&d);
    return (0);
}
