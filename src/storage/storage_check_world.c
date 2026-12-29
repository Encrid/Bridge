/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "bridge_cut.h"
#include "storage.h"
#include "storage_read.h"

static uint64_t check_heap(const bridge_world_t *w, range_t *list)
{
    const heap_t *h = &w->heap;
    uint32_t count = h->space.count;

    memcpy(list, h->space.gaps, count * sizeof(*list));
    for (uint32_t i = 0; i < h->count; i++)
        list[count++] = (range_t){ h->blocks[i].at - h->base,
            h->blocks[i].len };
    return (storage_check_apart(list, count, h->space.used));
}

static uint64_t check_arena(const bridge_world_t *w, range_t *list)
{
    uint32_t count = w->arena_space.count;

    memcpy(list, w->arena_space.gaps, count * sizeof(*list));
    for (const module_t *m = w->modules; m; m = m->next) {
        for (uint32_t i = 0; i < m->own_count; i++)
            list[count++] = (range_t){ m->owned[i].at - w->arena,
                m->owned[i].len };
    }
    return (storage_check_apart(list, count, w->arena_space.used));
}

static uint64_t count_room(const storage_t *r)
{
    const bridge_world_t *w = r->w;
    uint64_t room = (uint64_t)w->column_space.count + r->table_high
        + 2ull * r->type_room + w->heap.space.count + w->heap.count
        + w->arena_space.count + 1u;

    for (const module_t *m = w->modules; m; m = m->next)
        room += m->own_count;
    return (room);
}

void storage_keep_peaks(storage_t *r, uint32_t *peaks, bool put)
{
    bridge_world_t *w = r->w;
    uint32_t *at[5] = { &w->message_peak, &r->ref_peak, &w->heap.space.peak,
        &w->column_space.peak, &w->arena_space.peak };

    for (uint32_t i = 0; i < 5; i++) {
        if (put)
            *at[i] = peaks[i];
        else
            peaks[i] = *at[i];
    }
    r->high_most = storage_most_ids(r) + 1u;
    r->table_most = storage_most_tables(r) + 1u;
}

bool storage_check_world(storage_t *r, image_in_t *in)
{
    range_t *list = malloc((size_t)count_room(r) * sizeof(*list));
    uint64_t lost;

    if (!list)
        return (image_refuse(in, "there is no memory for the check of "
            "the world"));
    lost = storage_check_columns(r, list) | check_heap(r->w, list)
        | check_arena(r->w, list);
    free(list);
    return (image_check(in, lost != SPACE_OVERLAPS, "two places of the "
        "shared memory overlap") && storage_check_index(r, in)
        && storage_check_tables(r, in) && storage_check_sets(r, in)
        && storage_check_husks(r, in)
        && storage_check_refs(r, in) && storage_check_lists(r, in)
        && storage_check_queues(r, in) && image_check(in, !lost
            || BRIDGE_CUT(space_lost), "a part of the shared memory is no "
            "gap, and nothing holds it"));
}
