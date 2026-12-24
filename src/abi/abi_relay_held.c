/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "abi_declare.h"
#include "bridge_cut.h"

int abi_check_integer(module_t *m, const char *what, const schema_t *was,
    const schema_t *is)
{
    bool wide = BRIDGE_CUT(relay_enum_widen);
    bool same = BRIDGE_CUT(relay_enum_sign);
    bool fixed = BRIDGE_CUT(relay_enum_gain);

    if (((was->size != is->size) & !wide)
        | ((was->constant_count != is->constant_count) & fixed))
        return (abi_refuse(m, "%s is an integer of %u bytes here and was one "
            "of %u: every value kept of it would be read as another", what,
            is->size, was->size));
    if ((was->size != is->size) | (was->base == is->base) | same)
        return (0);
    return (abi_refuse(m, "%s is of the integer %s here and was of %s: every "
        "value kept of it would be read as another", what,
        schema_given_name(is->base), schema_given_name(was->base)));
}

int abi_check_held(relaying_t *l, const char *path,
    const declared_type_t *held, const declared_type_t *holds)
{
    char what[320];
    bool cut = BRIDGE_CUT(abi_relay_undescribed);

    snprintf(what, sizeof(what), "field '%s' of type '%s'", path, held->name);
    if (held != holds)
        return (abi_check_constants(l->m, what, held, &holds->s));
    if ((!l->bytes) | cut)
        return (0);
    return (abi_refuse(l->m, "%s has no old description here, and a relay "
        "reads no value of it without its old width and constants", what));
}
