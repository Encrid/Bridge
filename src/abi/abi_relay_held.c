/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "abi_declare.h"

#ifdef BRIDGE_CUT_UNDESCRIBED
constexpr bool DESCRIBED = false;
#else
constexpr bool DESCRIBED = true;
#endif

int abi_check_held(relaying_t *l, const char *path,
    const declared_type_t *held, const declared_type_t *holds)
{
    char what[320];

    snprintf(what, sizeof(what), "field '%s' of type '%s'", path, held->name);
    if (held != holds)
        return (abi_check_constants(l->m, what, held, &holds->s));
    if (!l->bytes || !DESCRIBED)
        return (0);
    return (abi_refuse(l->m, "%s has no old description here, and a relay "
        "reads no value of it without its old width and constants", what));
}
