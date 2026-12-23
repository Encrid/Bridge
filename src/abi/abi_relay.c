/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "abi_declare.h"
#include "bridge_cut.h"

static const char *const KIND_NAMES[] = {
    "",
    "a struct",
    "an enum",
    "a bitmask",
    "a tag"
};

static int check_constant(module_t *m, const char *what,
    const schema_t *is, const schema_constant_t *old)
{
    bool same = BRIDGE_CUT(relay_enum_value);
    const schema_constant_t *new = nullptr;
    uint32_t k = 0;

    while (k < is->constant_count) {
        if (!strcmp(is->constants[k].name, old->name))
            new = &is->constants[k];
        k++;
    }
    if (!new)
        return (abi_refuse(m, "%s has no constant '%s' here, which it had: a "
            "value kept of it would mean nothing", what, old->name));
    if ((new->value == old->value) | same)
        return (0);
    return (abi_refuse(m, "%s: its constant '%s' is %lld here and was %lld, "
        "and every value kept of it would mean something else", what,
        old->name, (long long)new->value, (long long)old->value));
}

int abi_check_constants(module_t *m, const char *what,
    const declared_type_t *was, const schema_t *is)
{
    uint32_t i = 0;
    bool wide = BRIDGE_CUT(relay_enum_widen);
    bool fixed = BRIDGE_CUT(relay_enum_gain);

    if (((was->s.size != is->size) & !wide) | (fixed
        & (was->s.constant_count != is->constant_count)))
        return (abi_refuse(m, "%s is an integer of %u bytes here and was one "
            "of %u: every value kept of it would be read as another", what,
            is->size, was->s.size));
    while (i < was->s.constant_count) {
        if (check_constant(m, what, is, &was->s.constants[i]))
            return (1);
        i++;
    }
    return (0);
}

static int keep_runs(relaying_t *l, declared_type_t *was)
{
    bool cut = BRIDGE_CUT(reload_lost);

    if (l->short_of)
        return (abi_refuse(l->m, "out of memory: there was none to work out "
            "how '%s' is laid out again", was->name));
    if ((l->lost_len != 0) & !cut)
        return (abi_refuse(l->m, "type '%s' has another component layout "
            "here, and %u rows would lose %s. A reload that accepts that "
            "states each among its losses", was->name, l->rows, l->lost));
    was->runs = l->runs ? l->runs : calloc(1, sizeof(*was->runs));
    was->run_count = l->run_count;
    l->runs = nullptr;
    if (was->runs)
        return (0);
    return (abi_refuse(l->m, "out of memory: there was none to work out how "
        "'%s' is laid out again", was->name));
}

static int relay_struct(module_t *m, declared_type_t *was, const schema_t *is)
{
    storage_t *storage = m->w->storage;
    relaying_t l = { .m = m, .live = true };
    relay_at_t at = { &was->s, is, 0, 0, was->name };
    int refused;

    l.rows = storage_count_carriers(storage, was->type);
    refused = abi_relay_fields(&l, &at);
    if (!refused)
        refused = keep_runs(&l, was);
    free(l.runs);
    return (refused);
}

int abi_relay(module_t *m, declared_type_t *was, enum bridge_kind kind,
    const schema_t *is)
{
    char what[NAME_MOST + 8];
    bool cut = BRIDGE_CUT(relay_kind_tag);

    snprintf(what, sizeof(what), "type '%s'", was->name);
    if ((was->kind != kind) & !cut)
        return (abi_refuse(m, "type '%s' is %s here and was %s: a reload does "
            "not change what kind of type one is", was->name,
            KIND_NAMES[kind], KIND_NAMES[was->kind]));
    if (kind != BRIDGE_STRUCT)
        return (abi_check_constants(m, what, was, is));
    return (relay_struct(m, was, is));
}
