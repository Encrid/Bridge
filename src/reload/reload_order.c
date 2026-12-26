/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "reload.h"

static const char *get_name(const reloading_t *r)
{
    const char *name = r->a->cfg.identity;

    return (name ? name : "");
}

static bool goes_before(const reloading_t *r, const reloading_t *other)
{
    bool cut = BRIDGE_CUT(reload_group_order);

    if (cut)
        return (false);
    if (r->old && other->old)
        return (r->old->place < other->old->place);
    if (r->old || other->old)
        return (r->old != nullptr);
    return (strcmp(get_name(r), get_name(other)) < 0);
}

void reload_order(bridge_world_t *w, reloading_t *reloads,
    const bridge_artifact_t *artifacts, uint32_t count)
{
    reloading_t r;
    uint32_t j;

    for (uint32_t i = 0; i < count; i++) {
        r = (reloading_t){ .w = w, .a = &artifacts[i] };
        r.old = module_find(w, get_name(&r));
        j = i;
        while (j && goes_before(&r, &reloads[j - 1])) {
            reloads[j] = reloads[j - 1];
            j--;
        }
        reloads[j] = r;
    }
}

static bool is_same(const reloading_t *r, const reloading_t *other)
{
    if (r->old || other->old)
        return (r->old == other->old);
    return (!strcmp(get_name(r), get_name(other)));
}

int reload_check_twice(bridge_world_t *w, const reloading_t *reloads,
    uint32_t count)
{
    const bool cut = BRIDGE_CUT(reload_group_version);
    const module_t *old;

    for (uint32_t i = 1; i < count; i++) {
        old = reloads[i].old;
        if (!is_same(&reloads[i], &reloads[i - 1]) | cut)
            continue;
        say_error(w, "module '%s' is not reloaded: the group names it twice",
            old ? old->identity : get_name(&reloads[i]));
        return (1);
    }
    return (0);
}
