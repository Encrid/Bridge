/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_read.h"
#include "storage_ref.h"

static void read_ref(storage_t *r, image_in_t *in, uint32_t i, uint32_t high)
{
    storage_ref_t ref = { .target = image_u64(in) };

    ref.holder = image_u32(in);
    ref.type = image_u32(in);
    ref.t_next = image_u32(in);
    ref.t_prev = image_u32(in);
    ref.h_next = image_u32(in);
    image_pad(in, 4);
    if (!image_check(in, ref.t_next < high && ref.t_prev < high
        && ref.h_next < high && ref.holder < r->w->entities
        && (uint32_t)ref.target < r->w->entities && (ref.type == REF_FREE
        || (ref.type < r->type_room && r->types[ref.type])), "a reference "
        "points outside its pool"))
        return;
    if (in->write)
        r->refs[i] = ref;
}

static void read_heads(image_in_t *in, uint32_t *heads, uint32_t high,
    uint32_t count)
{
    uint32_t head;

    for (uint32_t e = 0; e < count && !in->why; e++) {
        head = image_u32(in);
        if (image_check(in, head < high, "a list of references starts "
            "outside its pool") && in->write)
            heads[e] = head;
    }
}

static void clear_past(storage_t *r, uint32_t high, uint32_t used)
{
    size_t rest = (size_t)r->w->entities - r->high;

    memset(r->refs + high, 0, sizeof(*r->refs) * (r->w->references + 1u
        - high));
    memset(r->by_target + r->high, 0, 4u * rest);
    memset(r->by_holder + r->high, 0, 4u * rest);
    r->ref_used = used;
    r->ref_peak = used > r->ref_peak ? used : r->ref_peak;
}

void storage_restore_refs(storage_t *r, image_in_t *in)
{
    uint32_t high = image_u32(in);
    uint32_t head = image_u32(in);
    uint32_t used = image_u32(in);

    image_pad(in, 4);
    if (!image_check(in, r->refs ? high >= 1u && high <= r->w->references
        + 1u && head < high && used <= r->w->references : !high && !head
        && !used, "its references are more than [budget] references"))
        return;
    for (uint32_t i = 1; i < high && !in->why; i++)
        read_ref(r, in, i, high);
    if (!r->refs)
        return;
    read_heads(in, r->by_target, high, in->high);
    read_heads(in, r->by_holder, high, in->high);
    if (!in->write)
        return;
    r->ref_high = high;
    r->ref_free = head;
    clear_past(r, high, used);
}
