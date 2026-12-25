/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_image.h"
#include "storage_page.h"

static uint64_t count_runs(const storage_t *r, uint32_t since,
    uint32_t *runs)
{
    uint32_t end = r->ref_high + BRIDGE_CUT(read_past);
    uint64_t len = 0;
    bool was = false;
    bool now;

    for (uint32_t i = 1; i < end; i++) {
        now = is_since(r->ref_stamps[i], since);
        *runs += now && !was;
        len += now ? 32u + 8u * !was : 0u;
        was = now;
    }
    return (len);
}

static uint64_t count_pages(const storage_t *r, uint32_t since,
    uint32_t *pages)
{
    uint64_t len = 0;
    uint32_t n;

    for (uint32_t p = 0; (uint64_t)p * STAMP_PAGE < r->high; p++) {
        if (!is_since(r->head_stamps[p], since))
            continue;
        n = r->high - p * STAMP_PAGE;
        n = n < STAMP_PAGE ? n : STAMP_PAGE;
        *pages += 1;
        len += 8u + 8ull * n;
    }
    return (len);
}

static void put_runs(const storage_t *r, uint32_t since, image_out_t *o)
{
    uint32_t i = 1;
    uint32_t first;

    while (i < r->ref_high) {
        first = i;
        while (i < r->ref_high && is_since(r->ref_stamps[i], since))
            i++;
        if (i > first) {
            image_put_u32(o, first);
            image_put_u32(o, i - first);
        }
        for (uint32_t k = first; k < i; k++)
            storage_image_ref(&r->refs[k], o);
        i += i == first;
    }
}

static void put_pages(const storage_t *r, uint32_t since, image_out_t *o)
{
    uint32_t n;

    for (uint32_t p = 0; (uint64_t)p * STAMP_PAGE < r->high; p++) {
        if (!is_since(r->head_stamps[p], since))
            continue;
        n = r->high - p * STAMP_PAGE;
        n = n < STAMP_PAGE ? n : STAMP_PAGE;
        image_put_u32(o, p);
        image_put_u32(o, 0);
        image_put(o, r->by_target + p * STAMP_PAGE, 4ull * n);
        image_put(o, r->by_holder + p * STAMP_PAGE, 4ull * n);
    }
}

bool storage_delta_refs(const storage_t *r, image_out_t *o)
{
    uint32_t n[2] = {};
    uint64_t whole = 16u + 32ull * (r->ref_high - 1u) + 8ull * r->high;
    uint64_t part;

    if (!r->refs)
        return (false);
    part = 24u + count_runs(r, o->since, &n[0])
        + count_pages(r, o->since, &n[1]);
    if (part >= whole)
        return (false);
    image_put_u32(o, r->ref_high);
    image_put_u32(o, r->ref_free);
    image_put_u32(o, r->ref_used);
    image_put_u32(o, 1);
    image_put_u32(o, n[0]);
    image_put_u32(o, n[1]);
    put_runs(r, o->since, o);
    put_pages(r, o->since, o);
    return (true);
}
