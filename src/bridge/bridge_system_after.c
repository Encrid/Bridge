/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bits.h"
#include "bridge_inside.h"

static bool is_after(const bridge_system_t *s, const bridge_system_t *t)
{
    return (t->m == s->m && t->observer == s->observer
        && t->slot < s->slot && bits_has(s->stated_before, t->slot));
}

static int list_after(bridge_world_t *w, const bridge_system_t *s,
    uint32_t *out, int max)
{
    int count = 0;

    for (uint32_t i = 0; i < w->system_count; i++) {
        if (!is_after(s, w->systems[i]))
            continue;
        if (out && count < max)
            out[count] = i;
        count++;
    }
    return (count);
}

int bridge_system_after(bridge_world_t *w, uint32_t system, uint32_t *out,
    int max)
{
    bool owner;
    int result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner && system < w->system_count)
        result = list_after(w, w->systems[system], out, max);
    bridge_leave(w, owner);
    return (result);
}
