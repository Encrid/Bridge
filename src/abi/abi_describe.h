/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_ABI_DESCRIBE_H
    #define BRIDGE_SRC_ABI_DESCRIBE_H

    #include "abi.h"

typedef struct {
    module_t *m;
    bridge_lookup_t l;
    const declared_type_t *c;
    uint32_t constants;
    uint32_t text;
} describing_t;

const declared_type_t *abi_find_listed(const bridge_world_t *w,
    const char *name);

void abi_write_description(describing_t *d);

#endif
