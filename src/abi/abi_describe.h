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
    uint8_t *base;
    bridge_lookup_t l;
    const declared_type_t *c;
    uint32_t constants;
    uint32_t text;
} describing_t;

declared_type_t *abi_find_listed(const bridge_world_t *w, const char *name,
    size_t len);

int abi_read_lookup(describing_t *d, uint64_t at, const char *entry);

const declared_type_t *abi_find_described(const describing_t *d);

uint64_t abi_get_constants_at(const schema_t *s);

const char *abi_field_type(const schema_field_t *f);

uint64_t abi_measure_description(const declared_type_t *c);

void abi_write_description(describing_t *d);

#endif
