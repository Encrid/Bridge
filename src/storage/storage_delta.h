/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_DELTA_H
    #define BRIDGE_SRC_STORAGE_DELTA_H

    #include "storage_image.h"
    #include "storage_read.h"
    #include "storage_stamp.h"

typedef struct {
    const storage_t *r;
    image_in_t *d;
    image_in_t *b;
    image_out_t *o;
    uint64_t cur;
    uint64_t base;
    uint32_t high;
    uint32_t had;
    uint32_t top;
    uint32_t left;
    uint32_t rows;
    uint32_t was;
    uint32_t runs;
    uint64_t held;
} delta_merge_t;

typedef struct {
    image_in_t d;
    uint32_t left;
    uint32_t size;
    uint64_t first;
    uint64_t end;
    const uint8_t *bits;
} bit_runs_t;

static inline const uint8_t *delta_at(image_in_t *in, uint64_t at,
    uint64_t n)
{
    if (at > in->end || n > in->end - at) {
        (void)image_refuse(in, "it ends inside the section");
        return (nullptr);
    }
    return (in->at + at);
}

static inline uint32_t delta_peek(image_in_t *in)
{
    const uint8_t *at = delta_at(in, in->pos, 4);
    uint32_t v = UINT32_MAX;

    if (at)
        memcpy(&v, at, 4);
    return (v);
}

static inline void delta_copy(image_in_t *in, image_out_t *o, uint64_t n)
{
    const uint8_t *at = image_take(in, n);

    if (at)
        image_put(o, at, n);
}

bool storage_delta_follows(const storage_t *r, image_in_t *d,
    const uint8_t *was, uint64_t own);

bool storage_delta_target(storage_t *r, image_in_t *d, const uint8_t *full,
    uint64_t len);

void storage_merge_sections(delta_merge_t *m);

void storage_merge_index(delta_merge_t *m);

void storage_merge_rows(delta_merge_t *m);

void storage_merge_modules(delta_merge_t *m);

void storage_merge_refs(delta_merge_t *m);

void storage_merge_column(delta_merge_t *m, image_in_t *in, image_out_t *o);

void storage_merge_part(delta_merge_t *m, uint32_t t, uint32_t n);

void storage_merge_bytes(delta_merge_t *m, const uint8_t *base,
    uint32_t size, bool toggle);

void storage_merge_cells(delta_merge_t *m);

void storage_merge_space(delta_merge_t *m);

uint32_t storage_pass_blocks(image_in_t *in, image_out_t *o, uint32_t n);

void storage_merge_heap_part(delta_merge_t *m, uint32_t was, uint32_t count);

void storage_merge_shares_part(delta_merge_t *m);

void storage_merge_bits(delta_merge_t *m, const uint8_t *base,
    uint32_t size);

#endif
