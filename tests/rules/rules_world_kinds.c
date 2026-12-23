/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_world.h"

bool world_kind_none(world_run_t *a)
{
    world_table_t t;

    world_make(a, &t, WORLD_KEYS);
    t.config = BRIDGE_NO_CONFIG;
    return (world_try(a, &t, WORLD_NONE));
}

bool world_kind_valid(world_run_t *a)
{
    world_table_t t;
    bool ok = true;

    for (int i = 0; ok && i < 4; i++) {
        world_start(&t, WORLD_ME);
        world_fill(&t, &a->r, WORLD_KEYS, i < 2 ? i : 2);
        ok = world_try(a, &t, WORLD_VALID);
    }
    return (ok);
}

static bool load_first(world_run_t *a, bool keep)
{
    bridge_artifact_t art;

    host_state_guarded(&art, WORLD_FIRST, "settings");
    art.cfg.spawns = 32;
    art.cfg.persistent = 64;
    art.cfg.config = "game:Settings";
    if (bridge_load(a->h.w, &art))
        return (world_fail(a->t, "taken: the first module was refused: %s",
            world_heard()));
    if (!keep && bridge_unload(a->h.w, WORLD_FIRST))
        return (world_fail(a->t, "taken: the first unload was refused"));
    return (true);
}

bool world_kind_taken(world_run_t *a)
{
    world_table_t t;
    bool ok;

    world_make(a, &t, WORLD_KEYS);
    snprintf(t.why, sizeof(t.why), "its config is 'game:Settings', which is "
        "already the settings of module '%s'", WORLD_FIRST);
    ok = load_first(a, true) && world_try(a, &t, WORLD_TAKEN);
    if (ok && bridge_unload(a->h.w, WORLD_FIRST))
        ok = world_fail(a->t, "taken: the first unload was refused");
    t.why[0] = '\0';
    return (ok && load_first(a, false) && world_try(a, &t, WORLD_TAKEN));
}

bool world_kind_unset(world_run_t *a)
{
    world_table_t t;
    bool ok;

    world_make(a, &t, WORLD_KEYS);
    snprintf(t.why, sizeof(t.why), "config is unset");
    t.config = "";
    ok = world_try(a, &t, WORLD_UNSET);
    t.config = nullptr;
    return (ok && world_try(a, &t, WORLD_UNSET));
}
