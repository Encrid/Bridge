/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_work.h"
#include "schema.h"

bool schema_was(const schema_field_t *field, const char *name)
{
    const char *at = field->was;

    while (at && *at) {
        BRIDGE_WORK();
        if (!strcmp(at, name))
            return (true);
        at += strlen(at) + 1;
    }
    return (false);
}

schema_field_t *schema_field_named(const schema_t *s, const char *name)
{
    uint32_t k = 0;

    while (k < s->field_count && strcmp(s->fields[k].name, name)) {
        BRIDGE_WORK();
        k++;
    }
    return (k < s->field_count ? &s->fields[k] : nullptr);
}
