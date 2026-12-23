/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "bridge_inside.h"
#include "say.h"

static const char *const WHY[] = { "", "is in no range",
    "has the generation 0 or 4294967295", "is not free" };

static int place_now(bridge_world_t *w, const uint64_t *ids, uint32_t count)
{
    uint32_t i = 0;
    int why = 0;

    while (!why && i < count) {
        why = storage_claim(w->storage, ids[i]);
        i++;
    }
    if (!why) {
        for (i = 0; i < count; i++)
            storage_place(w->storage, ids[i]);
        return (0);
    }
    say_error(w, "the host spawns nothing: id %u of the list, at the index "
        "%u, %s", i - 1, (uint32_t)ids[i - 1], WHY[why]);
    while (--i)
        storage_unclaim(w->storage, ids[i - 1]);
    return (1);
}

static int take_now(bridge_world_t *w, uint32_t g, uint64_t *ids,
    uint32_t count)
{
    uint32_t low = w->ranges[g].low + BRIDGE_CUT(range_low);
    uint32_t got = 0;
    uint32_t index = count ? storage_take_ranged(w->storage, g) : 0;

    while (index) {
        ids[got] = storage_id_of(w->storage, index);
        got++;
        index = got < count ? storage_take_ranged(w->storage, g) : 0;
    }
    if (got == count) {
        for (uint32_t i = 0; i < count; i++)
            storage_place(w->storage, ids[i]);
        return (0);
    }
    say_error(w, "the host spawns nothing: range %u has %u free ids, and %u "
        "are asked", w->ranges[g].slot, got, count);
    while (got--)
        storage_free_ranged(w->storage, (uint32_t)ids[got]);
    w->ranges[g].low = low;
    return (1);
}

int bridge_spawn_at(bridge_world_t *w, const uint64_t *ids, uint32_t count)
{
    bool owner;
    int result = 1;

    if (!bridge_enter(w, &owner))
        return (1);
    if (owner && !bridge_check_call(w, nullptr)) {
        if (count && !ids)
            say_error(w, "the host spawns nothing: it gives no list");
        else
            result = place_now(w, ids, count);
    }
    bridge_leave(w, owner);
    return (result);
}

int bridge_spawn_in(bridge_world_t *w, uint32_t range, uint64_t *ids,
    uint32_t count)
{
    bool owner;
    int result = 1;

    if (!bridge_enter(w, &owner))
        return (1);
    if (owner && !bridge_check_call(w, nullptr)) {
        if (count && !ids)
            say_error(w, "the host spawns nothing: it gives no list");
        else if (range >= w->range_count)
            say_error(w, "the host spawns nothing: there is no range %u",
                range);
        else
            result = take_now(w, w->range_place[range], ids, count);
    }
    bridge_leave(w, owner);
    return (result);
}

uint32_t bridge_find_range(const bridge_world_t *w, const char *stem)
{
    for (uint32_t k = 0; k < w->range_count; k++)
        if (w->ranges[k].module && !strcmp(w->ranges[k].module, stem))
            return (k + 1);
    return (0);
}
