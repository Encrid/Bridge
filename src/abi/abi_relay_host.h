/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_ABI_RELAY_HOST_H
    #define BRIDGE_SRC_ABI_RELAY_HOST_H

    #include <string.h>

    #include "abi.h"
    #include "bridge_cut.h"

constexpr uint32_t DESCRIBED_LEAST = 32;
constexpr uint32_t RELAY_LEVELS = 64;

typedef struct {
    module_t *m;
    const bridge_buffer_t *was;
    uint32_t count;
    declared_type_t *olds;
    uint8_t *state;
    schema_name_t *names;
    uint32_t level;
} relay_olds_t;

typedef struct {
    relay_olds_t *o;
    const char *name;
    uint32_t deep;
} relay_finding_t;

static inline bool abi_fits_in(const bridge_buffer_t *b, uint32_t at,
    uint32_t len)
{
    return ((uint64_t)at + len <= b->len);
}

static inline bool abi_is_described(const bridge_buffer_t *b,
    const bridge_declared_t *d)
{
    const char *at = b->at;
    bool zero = BRIDGE_CUT(relay_name_zero);

    return (d->name_len && d->name_len <= NAME_MOST
        && d->kind >= BRIDGE_STRUCT && d->kind <= BRIDGE_TAG
        && abi_fits_in(b, d->name, d->name_len)
        && abi_fits_in(b, d->desc, d->desc_len)
        && (zero || !memchr(at + d->name, '\0', d->name_len))
        && memchr(at + d->name, ':', d->name_len));
}

static inline int abi_read_sized(module_t *m, const bridge_buffer_t *b,
    uint32_t i, bridge_description_t *h)
{
    uint32_t size = 0;

    *h = (bridge_description_t){};
    if (b->at && b->len >= sizeof(size))
        memcpy(&size, b->at, sizeof(size));
    if (size > sizeof(*h))
        return (abi_refuse(m, "description %u has %u bytes, and this Bridge "
            "reads %u at most", i, size, (uint32_t)sizeof(*h)));
    if (size < DESCRIBED_LEAST || b->len < size)
        return (abi_refuse(m, "description %u is shorter than a "
            "description", i));
    memcpy(h, b->at, size);
    return (0);
}

int abi_read_old(relay_olds_t *o, uint32_t i);

void abi_sort_olds(relay_olds_t *o);

[[nodiscard]] uint32_t abi_find_old_name(const relay_olds_t *o,
    const char *name);

int abi_read_olds(relay_olds_t *o);

void abi_free_olds(relay_olds_t *o);

int64_t abi_relay_value(relay_olds_t *o, const bridge_relay_t *r);

#endif
