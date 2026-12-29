/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_image.h"
#include "storage_stamp.h"

static bool is_page_since(const storage_t *r, uint32_t page, uint32_t since)
{
    return (is_since(r->page_stamps[page], since));
}

static bool is_index_parted(const storage_t *r, uint32_t since,
    uint32_t pages, uint32_t *count)
{
    uint64_t part = 0;
    uint64_t whole = (12ull * r->high + 7u) / 8u * 8u
        + 16ull * ((r->high + 63u) / 64u);
    uint32_t n;

    for (uint32_t p = 0; p < pages + BRIDGE_CUT(page_returned); p++) {
        if (!is_page_since(r, p, since))
            continue;
        n = r->high - p * STAMP_PAGE;
        n = n < STAMP_PAGE ? n : STAMP_PAGE;
        part += 8u + (12ull * n + 7u) / 8u * 8u + 16ull * ((n + 63u) / 64u);
        *count += 1;
    }
    return (part < whole);
}

static void put_page(const storage_t *r, uint32_t page, image_out_t *o)
{
    uint32_t first = page * STAMP_PAGE;
    uint32_t n = r->high - first < STAMP_PAGE ? r->high - first : STAMP_PAGE;

    image_put_u32(o, page);
    image_put_u32(o, 0);
    image_put(o, r->index + first, 12ull * n);
    image_put_zero(o, (8u - 12ull * n % 8u) % 8u);
    storage_image_bits(o, r->spare, first, n);
    storage_image_bits(o, r->husks, first, n);
}

bool storage_delta_index(const storage_t *r, image_out_t *o)
{
    uint32_t pages = (uint32_t)(((uint64_t)r->high + STAMP_PAGE - 1u)
        / STAMP_PAGE);
    uint32_t count = 0;
    bool parted = is_index_parted(r, o->since, pages, &count);

    image_put_u32(o, r->high);
    image_put_u32(o, r->free_head);
    image_put_u32(o, parted ? count : 0);
    image_put_u32(o, !parted);
    for (uint32_t p = 0; parted && p < pages; p++)
        if (is_page_since(r, p, o->since))
            put_page(r, p, o);
    return (parted);
}

uint64_t storage_column_len(const storage_t *r, uint32_t id, uint32_t rows)
{
    const storage_type_t *type = id < r->type_room ? r->types[id] : nullptr;
    uint64_t len;

    if (!type)
        return (UINT64_MAX);
    len = (uint64_t)type->size * rows;
    len += (8u - len % 8u) % 8u;
    if (type->kept == BRIDGE_TOGGLE)
        len += 8ull * ((rows + 63u) / 64u);
    return (len);
}
