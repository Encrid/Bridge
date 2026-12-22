/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "storage.h"
#include "storage_delta.h"

static uint64_t merge(const storage_t *r, image_in_t *d, const uint8_t *was,
    uint8_t *full)
{
    image_in_t in = *d;
    image_in_t base = { .at = was, .pos = IMAGE_HEAD };
    image_out_t o = { .at = full };
    delta_merge_t m = { r, &in, &base, &o };

    memcpy(&base.end, was + 24, 8);
    image_put(&o, d->at, 12);
    image_put_u32(&o, IMAGE_FULL);
    image_put(&o, d->at + 16, 24);
    storage_merge_sections(&m);
    if (full)
        memcpy(full + 24, &o.len, 8);
    if (in.why)
        (void)image_refuse(d, in.why);
    return (o.len);
}

static uint8_t *take_merged(storage_t *r, image_in_t *d, uint64_t *len)
{
    uint64_t own = storage_take_image(r, nullptr, 0);
    uint8_t *was = malloc((size_t)own);
    uint8_t *full = nullptr;

    if (!was)
        (void)image_refuse(d, "there is no memory for a copy of the world");
    else
        (void)storage_take_image(r, was, own);
    if (was && storage_delta_follows(r, d, was, own))
        *len = merge(r, d, was, nullptr);
    if (!d->why)
        full = malloc((size_t)*len);
    if (!d->why && !full)
        (void)image_refuse(d, "there is no memory for the image of the delta");
    if (full)
        (void)merge(r, d, was, full);
    free(was);
    return (full);
}

static enum storage_applied apply_delta(storage_t *r, const void *at,
    uint64_t len, char *why)
{
    image_in_t d = { .at = at, .end = len };
    uint8_t *full = nullptr;
    uint64_t size = 0;
    enum storage_applied refused = STORAGE_REFUSED;

    if (!storage_check_head(&d, IMAGE_DELTA))
        full = take_merged(r, &d, &size);
    if (full && storage_delta_target(r, &d, full, size))
        refused = storage_apply_image(r, full, size, why);
    else
        (void)snprintf(why, 256, "%s", d.why);
    r->delta_summed = refused == STORAGE_APPLIED;
    free(full);
    return (refused);
}

enum storage_applied storage_apply_any(storage_t *r, const void *at,
    uint64_t len, char *why)
{
    uint32_t kind = 0;

    if (len >= 16)
        memcpy(&kind, (const uint8_t *)at + 12, 4);
    if (kind == IMAGE_DELTA)
        return (apply_delta(r, at, len, why));
    return (storage_apply_image(r, at, len, why));
}
