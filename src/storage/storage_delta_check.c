/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_delta.h"

bool storage_delta_follows(const storage_t *r, image_in_t *d,
    const uint8_t *was, uint64_t own)
{
    image_out_t sum = { .hash = IMAGE_BASIS, .hashing = true };
    uint32_t v[3] = {};

    memcpy(v, d->at + 16, 4);
    memcpy(&v[1], d->at + IMAGE_HEAD, 8);
    if (!image_check(d, !v[2], "a pad byte is not 0")
        || !image_check(d, is_since(v[0], v[1] + 1u), "the delta was not "
        "taken after the tick that it starts from")
        || !image_check(d, r->following && v[1] == r->w->ticks, "the world "
        "did not apply the image that the delta follows"))
        return (false);
    image_put(&sum, was + IMAGE_HEAD, own - IMAGE_HEAD);
    return (image_check(d, sum.hash == r->follows_sum, "the world changed "
        "after the image that the delta follows"));
}

bool storage_delta_target(storage_t *r, image_in_t *d, const uint8_t *full,
    uint64_t len)
{
    image_out_t sum = { .hash = IMAGE_BASIS, .hashing = true };

    memcpy(&r->delta_sum, d->at + IMAGE_HEAD + 8, 8);
    image_put(&sum, full + IMAGE_HEAD, len - IMAGE_HEAD);
    return (image_check(d, (sum.hash == r->delta_sum)
        | BRIDGE_CUT(storage_delta_target), "the join differs from "
        "the state that the delta states"));
}
