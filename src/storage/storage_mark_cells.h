/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_MARK_CELLS_H
    #define BRIDGE_SRC_STORAGE_MARK_CELLS_H

    #include <stddef.h>
    #include <stdint.h>
    #include <string.h>

typedef struct {
    const uint8_t *values;
    const uint64_t *bits;
    uint32_t size;
    bool toggle;
} mark_source_t;

static inline uint8_t mark_bit(const mark_source_t *s, uint32_t i)
{
    return ((uint8_t)(s->bits[i / 64u] >> (i % 64u) & 1u));
}

static inline bool mark_is_same(const mark_source_t *s, uint32_t i,
    const uint8_t *cell)
{
    if (memcmp(cell, s->values + (size_t)i * s->size, s->size))
        return (false);
    return (!s->toggle || cell[s->size] == mark_bit(s, i));
}

static inline void mark_put(const mark_source_t *s, uint32_t i, uint8_t *cell)
{
    memcpy(cell, s->values + (size_t)i * s->size, s->size);
    if (s->toggle)
        cell[s->size] = mark_bit(s, i);
}

#endif
