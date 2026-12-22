/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_delta.h"

static void move(image_in_t *in, image_out_t *o, uint64_t n)
{
    if (o)
        delta_copy(in, o, n);
    else
        (void)image_take(in, n);
}

static void move_queue(image_in_t *in, image_out_t *o)
{
    const uint8_t *head = delta_at(in, in->pos, 8);
    uint32_t v[2] = {};
    uint64_t at = 0;
    uint32_t size;

    if (head)
        memcpy(v, head, 8);
    move(in, o, 8u + 16ull * v[1]);
    while (at < v[0] && !in->why) {
        head = delta_at(in, in->pos, 24);
        size = 0;
        if (head)
            memcpy(&size, head + 16, 4);
        move(in, o, 24u + (size + 7ull) / 8u * 8u);
        at += BRIDGE_CHANGE_HEAD + (size + 7ull) / 8u * 8u;
    }
}

static uint32_t put_head(delta_merge_t *m, uint32_t *count)
{
    const uint8_t *h = delta_at(m->d, m->d->pos, 32);
    const uint8_t *g = delta_at(m->b, m->b->pos, 32);
    uint32_t flags = 0;

    if (!h || !g)
        return (0);
    memcpy(&flags, h, 4);
    memcpy(&count[0], h + 24, 4);
    memcpy(&count[1], g + 24, 4);
    image_put_u32(m->o, flags & ~2u);
    image_put(m->o, h + 4, 28);
    m->d->pos += 32;
    m->b->pos += 32;
    return (flags);
}

static void merge_module(delta_merge_t *m)
{
    uint32_t n[4] = {};
    bool part = put_head(m, n) & 2u;
    const uint8_t *tail = part ? image_take(m->d, 8) : nullptr;

    if (m->d->why || m->b->why)
        return;
    n[2] = n[0];
    if (tail) {
        memcpy(&n[2], tail, 4);
        memcpy(&n[3], tail + 4, 4);
    }
    if (!image_check(m->d, !n[3], "a pad byte is not 0")
        || !image_check(m->d, n[2] <= n[0] && n[0] - n[2] <= n[1], "a module "
        "of the delta keeps ids that its image does not hold"))
        return;
    move(m->b, nullptr, 8ull * (n[1] - (n[0] - n[2])));
    move(m->b, m->o, 8ull * (n[0] - n[2]));
    move(m->d, m->o, 8ull * n[2]);
    move_queue(m->d, m->o);
    move_queue(m->b, nullptr);
}

void storage_merge_modules(delta_merge_t *m)
{
    const bridge_world_t *w = m->r->w;

    for (const module_t *k = w->modules; k && !m->d->why; k = k->next) {
        merge_module(m);
        for (uint32_t i = 0; k->workers && i + 1u < k->split; i++)
            merge_module(m);
    }
}
