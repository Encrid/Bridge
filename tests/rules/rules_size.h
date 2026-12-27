/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_SIZE_H
    #define TEST_RULES_SIZE_H

    #include <string.h>

    #include "rules_spoiled.h"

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

/* Gives a row of the runs that is as it was, or -1. The reader passed them. */
int64_t size_find_same(uint32_t *run, uint32_t runs,
    const size_column_t *was, const uint64_t *now);

/* What the delta d of the image was to the image now holds with no change. */
bool size_check_rows(const rules_bytes_t b[3], char *why, size_t room);
bool size_check_cells(const rules_bytes_t b[3], char *why, size_t room);

#endif
