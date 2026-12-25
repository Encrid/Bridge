/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_entry.h"
#include "bridge_cut.h"

const void *abi_read_value(module_t *m, const declared_type_t *c,
    uint64_t at)
{
    bool tagged = BRIDGE_CUT(abi_tag_value);
    const void *value = c->zero;

    if ((!c->size && at != BRIDGE_ZEROED) & !tagged) {
        abi_refuse(m, "attach: '%s' is a tag, and is handed a value",
            c->name);
        return (nullptr);
    }
    if (at != BRIDGE_ZEROED)
        value = get_scratch(m, at, c->size);
    if (!value)
        abi_refuse(m, "attach: the value lies outside the scratch arena");
    return (value);
}
