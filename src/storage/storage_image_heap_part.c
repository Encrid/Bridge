/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"
#include "storage_space_marks.h"

static bool is_listed(const heap_mark_t *c, uint32_t i, uint32_t since)
{
    if (i == c->count)
        return (is_since(c->tail, since));
    return (is_since(c->ticks[i], since) || is_since(c->gaps[i], since));
}

static bool is_heap_parted(const storage_t *r, const image_out_t *o,
    uint32_t *n)
{
    const heap_mark_t *c = r->heap_mark;
    uint64_t part = 8;
    uint64_t whole = 0;

    if (!o->delta || !c || is_since(c->born, o->since))
        return (false);
    for (uint32_t i = 0; i <= c->count; i++) {
        whole += i < c->count ? 24ull + c->blocks[i].len : 0;
        if (!is_listed(c, i, o->since))
            continue;
        *n += 1;
        part += 32ull + (i < c->count && is_since(c->ticks[i], o->since)
            ? c->blocks[i].len : 0);
    }
    return (part < whole);
}

static void put_entry(const storage_t *r, uint32_t i, uint32_t prev,
    image_out_t *o)
{
    const heap_mark_t *c = r->heap_mark;
    const heap_block_t *b = i < c->count ? &c->blocks[i] : nullptr;
    bool bytes = b && is_since(c->ticks[i], o->since);

    image_put_u32(o, prev);
    image_put_u32(o, b ? b->at : HEAP_TAIL);
    image_put_u32(o, b ? b->len : 0);
    image_put_u32(o, b ? b->type : 0);
    image_put_u64(o, b ? b->owner : 0);
    image_put_u32(o, bytes);
    image_put_u32(o, 0);
    if (bytes)
        image_put(o, r->w->shared + b->at, b->len);
}

bool storage_image_heap_part(const storage_t *r, image_out_t *o)
{
    const heap_mark_t *c = r->heap_mark;
    uint32_t n = 0;
    bool parted = is_heap_parted(r, o, &n);

    if (o->delta) {
        image_put_u32(o, parted);
        image_put_u32(o, 0);
    }
    if (parted) {
        image_put_u32(o, n);
        image_put_u32(o, 0);
    }
    for (uint32_t i = 0; parted && i <= c->count; i++) {
        if (is_listed(c, i, o->since))
            put_entry(r, i, i ? c->blocks[i - 1].at : 0, o);
    }
    return (parted);
}
