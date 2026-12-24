/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_declare.h"
#include "bridge_cut.h"
#include "hash.h"

uint64_t abi_hash_text(const char *s, size_t n)
{
    return (hash_fnv1a(s, n));
}

static int check_kind(declaring_t *g)
{
    const bridge_declaration_t *d = &g->d;
    bool bare = BRIDGE_CUT(abi_no_namespace);
    bool unset = BRIDGE_CUT(abi_kind_unset);
    bool tagged = BRIDGE_CUT(abi_tag_bytes);

    g->bare = strchr(g->name, ':');
    if ((!g->bare) & !bare)
        return (abi_refuse(g->m, "type '%s' has no namespace", g->name));
    if ((d->kind < BRIDGE_STRUCT) & !unset)
        return (abi_refuse(g->m, "type '%s': its kind is unset", g->name));
    if (d->kind > BRIDGE_TAG)
        return (abi_refuse(g->m, "type '%s': its kind is %u, which is no "
            "value of enum bridge_kind", g->name, (unsigned)d->kind));
    if ((d->kind == BRIDGE_TAG && (d->size || d->desc_len)) & !tagged)
        return (abi_refuse(g->m, "type '%s' is a tag, and a tag has no bytes "
            "and no descriptor", g->name));
    return (0);
}

int abi_check_name(module_t *m, const char *what, const char *name,
    uint32_t len)
{
    bool zero = BRIDGE_CUT(abi_name_zero);

    if (!len || len > NAME_MOST)
        return (abi_refuse(m, "%s: its name has %u bytes, and a name has 1 to "
            "%u", what, len, NAME_MOST));
    if ((name && memchr(name, 0, len)) & !zero)
        return (abi_refuse(m, "%s: its name has a zero byte", what));
    return (0);
}

int abi_check_stated(declaring_t *g)
{
    const char *desc = g->d.kind == BRIDGE_TAG ? "" : g->desc;

    if (check_kind(g) || abi_check_policy(g) || abi_check_on_destroy(g)
        || abi_check_on_clone(g))
        return (1);
    g->print = abi_hash_text(desc, g->d.desc_len) ^ g->d.kind;
    return (0);
}
