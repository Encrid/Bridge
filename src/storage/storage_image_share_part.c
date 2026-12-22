/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"
#include "storage_space_marks.h"

static bool is_chunk(const storage_t *r, const range_t *range, uint32_t k,
    uint32_t since)
{
    uint32_t off = range->at - r->w->arena + k * SHARE_CHUNK;

    return (is_since(r->share_mark->ticks[off / SHARE_CHUNK], since));
}

static bool next_run(const storage_t *r, const range_t *range, uint32_t *at,
    uint32_t since)
{
    uint32_t chunks = (at[2] + SHARE_CHUNK - 1u) / SHARE_CHUNK;
    uint32_t k = at[1];

    while (k < chunks && !is_chunk(r, range, k, since))
        k++;
    if (k == chunks)
        return (false);
    at[0] = k;
    while (k < chunks && is_chunk(r, range, k, since))
        k++;
    at[1] = k;
    return (true);
}

static void put_run(const storage_t *r, const range_t *range,
    const uint32_t *at, image_out_t *o)
{
    uint32_t from = at[0] * SHARE_CHUNK;
    uint32_t to = at[1] * SHARE_CHUNK < at[2] ? at[1] * SHARE_CHUNK : at[2];

    image_put_u32(o, at[0]);
    image_put_u32(o, at[1] - at[0]);
    image_put(o, r->w->shared + range->at + from, to - from);
    image_put_zero(o, (8u - (to - from) % 8u) % 8u);
}

bool storage_image_shares_parted(const storage_t *r, const image_out_t *o)
{
    return (o->delta && r->share_mark
        && !is_since(r->share_mark->born, o->since));
}

bool storage_image_share_part(const storage_t *r, const range_t *range,
    uint32_t use, image_out_t *o)
{
    uint32_t at[3] = { 0, 0, use };
    uint32_t n = 0;

    if (!storage_image_shares_parted(r, o))
        return (false);
    while (next_run(r, range, at, o->since))
        n++;
    image_put_u32(o, n);
    image_put_u32(o, 0);
    at[1] = 0;
    while (next_run(r, range, at, o->since))
        put_run(r, range, at, o);
    return (true);
}
