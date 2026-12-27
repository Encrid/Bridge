/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_SIZE_H
    #define TEST_RULES_SIZE_H

    #include <string.h>

    #include "rules_spoiled.h"

/* The rest of a section. Past its end it gives UINT32_MAX and null. */
typedef struct {
    const uint8_t *at;
    uint64_t left;
} size_read_t;

/*
** The values of 1 column in an image: the bits, if its type has some, and
** then the bytes. The entity of each row is null where the row is the entity.
*/
typedef struct {
    const uint8_t *bits;
    const uint8_t *values;
    const uint64_t *who;
    uint32_t count;
    uint32_t size;
} size_column_t;

static inline size_read_t size_open(rules_bytes_t b, uint32_t id)
{
    uint64_t at;
    const uint64_t len = rules_section(b, id, &at);

    return ((size_read_t){ b.at + at + 16, len });
}

static inline const uint8_t *size_take(size_read_t *r, uint64_t n)
{
    const uint8_t *at = r->at;
    const uint64_t len = (n + 7u) & ~7ull;

    if (len > r->left) {
        r->left = 0;
        return (nullptr);
    }
    r->at += len;
    r->left -= len;
    return (at);
}

/* The next 2 words. */
static inline bool size_words(size_read_t *r, uint32_t v[2])
{
    const uint8_t *at = size_take(r, 8);

    v[0] = UINT32_MAX;
    v[1] = UINT32_MAX;
    if (at)
        memcpy(v, at, 8);
    return (at != nullptr);
}

static inline size_column_t size_column(size_read_t *r, uint32_t count,
    uint32_t size, bool bits)
{
    size_column_t c = { .count = count, .size = size };

    c.bits = bits ? size_take(r, 8ull * ((count + 63u) / 64u)) : nullptr;
    c.values = size_take(r, (uint64_t)size * count);
    return (c);
}

/* The runs of a part of a delta. Gives a row that is as it was, or -1. */
int64_t size_find_same(size_read_t *d, uint32_t runs,
    const size_column_t *was, const uint64_t *now);

/* What the delta d of the image was to the image now holds with no change. */
bool size_check_rows(const rules_bytes_t b[3], char *why, size_t room);
bool size_check_cells(const rules_bytes_t b[3], char *why, size_t room);

#endif
