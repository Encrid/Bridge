/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "bridge_cut.h"
#include "storage.h"
#include "storage_image.h"
#include "storage_read.h"

static const uint8_t *read_name(image_in_t *in, uint32_t *len)
{
    const uint8_t *at;

    *len = image_u32(in);
    at = image_take(in, *len);
    image_pad(in, (4u - *len % 4u) % 4u);
    return (at);
}

static void read_kind(const storage_t *r, image_in_t *in, storage_seed_t *s)
{
    s->id = image_u32(in);
    s->slot = image_u32(in);
    (void)image_u32(in);
    (void)image_u32(in);
    (void)image_u64(in);
    s->name = read_name(in, &s->len);
    (void)image_check(in, s->id < r->w->max_types
        && s->slot < r->type_room,
        "a type of the image is past [budget] types");
}

static void read_seeds(storage_t *r, image_in_t *in)
{
    uint32_t count = image_u32(in);
    uint32_t len;

    for (uint32_t i = 0; i < count && !in->why; i++) {
        (void)read_name(in, &len);
        (void)image_u32(in);
    }
    count = image_u32(in);
    if (!image_check(in, count <= r->type_room, "it holds more types than "
        "[budget] types"))
        return;
    r->seeds = calloc(count + 1u, sizeof(*r->seeds));
    if (!image_check(in, r->seeds != nullptr, "there is no memory for the "
        "seed"))
        return;
    for (uint32_t i = 0; i < count && !in->why; i++)
        read_kind(r, in, &r->seeds[i]);
    r->seed_count = in->why ? 0 : count;
}

static void take_text(storage_t *r, image_in_t *in)
{
    uint64_t body = 0;

    if (!storage_check_head(in, IMAGE_FULL) && image_head(in, &body))
        r->seed_text = malloc((size_t)body + 1u);
    if (!in->why && !r->seed_text)
        (void)image_refuse(in, "there is no memory for the seed");
    if (in->why)
        return;
    memcpy(r->seed_text, in->at + in->pos, (size_t)body);
    *in = (image_in_t){ .at = r->seed_text, .end = body };
    read_seeds(r, in);
}

int storage_seed_image(storage_t *r, const void *at, uint64_t len,
    char *why)
{
    image_in_t in = { .at = at, .end = len, .section = 1 };
    storage_seed_t *seeds = r->seeds;
    uint8_t *text = r->seed_text;
    uint32_t count = r->seed_count;

    r->seeds = nullptr;
    r->seed_text = nullptr;
    take_text(r, &in);
    if (!in.why) {
        free(seeds);
        free(text);
        return (0);
    }
    storage_drop_seeds(r);
    r->seeds = seeds;
    r->seed_text = text;
    r->seed_count = count * !BRIDGE_CUT(seed_kept);
    (void)snprintf(why, 256, "%s", in.why);
    return (1);
}
