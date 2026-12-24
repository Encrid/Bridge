/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_inside.h"
#include "say.h"

static bool mark_rows(bridge_world_t *w)
{
    if (storage_mark_rows(w->storage))
        return (true);
    say_error(w, "the take is refused: there is no memory for the marks of "
        "the rows");
    return (false);
}

int64_t bridge_take_image(bridge_world_t *w, bridge_buffer_t out)
{
    bool owner;
    int64_t result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner && !bridge_check_call(w, nullptr) && mark_rows(w))
        result = (int64_t)storage_take_image(w->storage, out.at,
            out.at ? out.len : 0);
    bridge_leave(w, owner);
    return (result);
}

static int64_t take_delta(bridge_world_t *w, uint32_t since,
    bridge_buffer_t out)
{
    if (!w->track_changes) {
        say_error(w, "the delta is refused: it needs track_changes");
        return (-1);
    }
    if (!mark_rows(w))
        return (-1);
    return ((int64_t)storage_take_delta(w->storage, since, out.at,
        out.at ? out.len : 0));
}

int64_t bridge_take_delta(bridge_world_t *w, uint32_t since,
    bridge_buffer_t out)
{
    bool owner;
    int64_t result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner && !bridge_check_call(w, nullptr))
        result = take_delta(w, since, out);
    bridge_leave(w, owner);
    return (result);
}

int bridge_checksum(bridge_world_t *w, uint64_t *out)
{
    bool owner;
    int result = -1;

    if (!out || !bridge_enter(w, &owner))
        return (-1);
    if (owner && !bridge_check_call(w, nullptr)) {
        *out = storage_sum_image(w->storage);
        result = 0;
    }
    bridge_leave(w, owner);
    return (result);
}
