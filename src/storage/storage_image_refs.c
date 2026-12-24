/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"

void storage_image_ref(const storage_ref_t *ref, image_out_t *o)
{
    image_put_u64(o, ref->target);
    image_put_u32(o, ref->holder);
    image_put_u32(o, ref->type);
    image_put_u32(o, ref->t_next);
    image_put_u32(o, ref->t_prev);
    image_put_u32(o, ref->h_next);
    image_put_u32(o, 0);
}

void storage_image_refs(const storage_t *r, image_out_t *o)
{
    uint32_t high = r->refs ? r->ref_high : 0;

    if (o->delta && storage_delta_refs(r, o))
        return;
    image_put_u32(o, high);
    image_put_u32(o, r->refs ? r->ref_free : 0);
    image_put_u32(o, r->refs ? r->ref_used : 0);
    image_put_u32(o, 0);
    for (uint32_t i = 1; i < high; i++)
        storage_image_ref(&r->refs[i], o);
    if (!r->refs)
        return;
    image_put(o, r->by_target, 4ull * r->high);
    image_put(o, r->by_holder, 4ull * r->high);
}
