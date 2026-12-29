/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_IMAGE_H
    #define BRIDGE_SRC_STORAGE_IMAGE_H

    #include <string.h>

    #include "bridge_cut.h"
    #include "storage_inside.h"

static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__);

constexpr uint64_t IMAGE_MAGIC = 0x474d494744495242ull;
constexpr uint32_t IMAGE_VERSION = 1;
constexpr uint32_t IMAGE_FULL = 1;
constexpr uint32_t IMAGE_DELTA = 2;
constexpr uint32_t IMAGE_HEAD = 40;
constexpr uint32_t IMAGE_DELTA_HEAD = 56;
constexpr uint32_t IMAGE_SECTIONS = 11;
constexpr uint64_t IMAGE_PRIME = 1'099'511'628'211ull;
constexpr uint64_t IMAGE_BASIS = 14'695'981'039'346'656'037ull;
constexpr uint64_t IMAGE_SHAPE_BASIS = 1'469'598'103'934'665'603ull;

typedef struct {
    uint8_t *at;
    uint64_t len;
    uint64_t hash;
    uint32_t since;
    uint32_t run[2];
    bool hashing;
    bool delta;
} image_out_t;

typedef void (*image_section_fn_t)(const storage_t *r, image_out_t *o);

static inline void image_put(image_out_t *o, const void *bytes, uint64_t n)
{
    const uint8_t *b = bytes;

    if (o->at && n)
        memcpy(o->at + o->len, b, (size_t)n);
    for (uint64_t i = 0; o->hashing && i < n; i++)
        o->hash = (o->hash ^ b[i]) * IMAGE_PRIME;
    o->len += n;
}

static inline void image_put_u32(image_out_t *o, uint32_t v)
{
    image_put(o, &v, 4);
}

static inline void image_put_u64(image_out_t *o, uint64_t v)
{
    image_put(o, &v, 8);
}

static inline void image_put_zero(image_out_t *o, uint64_t n)
{
    static const uint8_t zero[9] = { [8] = 1 };

    for (; n > 8; n -= 8)
        image_put(o, zero + BRIDGE_CUT(storage_image_zero), 8);
    image_put(o, zero, n);
}

static inline void image_put_text(image_out_t *o, const char *text)
{
    uint32_t len = (uint32_t)strlen(text);

    image_put_u32(o, len);
    image_put(o, text, len);
    image_put_zero(o, (4u - len % 4u) % 4u);
}

void storage_image_kinds(const storage_t *r, image_out_t *o);

void storage_image_manifest(const storage_t *r, image_out_t *o);

void storage_image_world(const storage_t *r, image_out_t *o);

void storage_image_index(const storage_t *r, image_out_t *o);

void storage_image_tables(const storage_t *r, image_out_t *o);

void storage_image_rows(const storage_t *r, image_out_t *o);

void storage_image_part(const storage_t *r, uint32_t t, image_out_t *o);

bool storage_image_heap_part(const storage_t *r, image_out_t *o);
bool storage_image_shares_parted(const storage_t *r, const image_out_t *o);
bool storage_image_share_part(const storage_t *r, const range_t *range,
    uint32_t use, image_out_t *o);
bool storage_image_parted(const storage_t *r, const image_out_t *o);
bool storage_image_cell_part(const storage_t *r, uint32_t slot,
    image_out_t *o);

void storage_image_cells(const storage_t *r, image_out_t *o);

void storage_image_refs(const storage_t *r, image_out_t *o);

void storage_image_ref(const storage_ref_t *ref, image_out_t *o);

bool storage_delta_refs(const storage_t *r, image_out_t *o);

void storage_image_space(const storage_t *r, image_out_t *o);

void storage_image_modules(const storage_t *r, image_out_t *o);

void storage_image_found(const bridge_world_t *w, image_out_t *o);

void storage_image_systems(const storage_t *r, image_out_t *o);

void storage_image_messages(const storage_t *r, image_out_t *o);

void storage_image_bits(image_out_t *o, const uint64_t *bits, uint32_t first,
    uint32_t n);

bool storage_delta_index(const storage_t *r, image_out_t *o);

uint64_t storage_column_len(const storage_t *r, uint32_t id, uint32_t rows);

uint64_t storage_image_shape(const storage_t *r);

void storage_image_sections(const storage_t *r, image_out_t *o);

#endif
