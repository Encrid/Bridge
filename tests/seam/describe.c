/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static void load_kinds(host_t *h, const char *identity, const char *file)
{
    bridge_artifact_t a;

    host_state_plain(&a, identity, nullptr);
    host_name_module(&a, file);
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_load(h, &a);
}

static void reload_kinds(host_t *h, const char *file)
{
    bridge_artifact_t a;

    host_state_plain(&a, "kind:one@0.2.0", nullptr);
    host_name_module(&a, file);
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_reload(h, &a);
}

static void load_world(host_t *h, const char *world)
{
    if (strcmp(world, "alone"))
        load_kinds(h, "kind:one@0.1.0", strcmp(world, "turned") ? "kinds"
            : "kinds-turned");
    if (!strcmp(world, "two"))
        load_kinds(h, "kind:two@0.1.0", "kinds");
    if (!strcmp(world, "other"))
        load_kinds(h, "other:two@0.1.0", "kinds-other");
}

static void change_world(host_t *h, const char *world)
{
    if (!strcmp(world, "two") || !strcmp(world, "other"))
        host_unload(h, "kind:one@0.1.0");
    if (!strcmp(world, "reload"))
        reload_kinds(h, "kinds");
    if (!strcmp(world, "wide"))
        reload_kinds(h, "kinds-wide");
}

void test_describe(host_t *h)
{
    char world[16] = "";
    char look[24] = "";
    bridge_artifact_t a;

    if (sscanf(h->arg, "%15s %23s", world, look) != 2 || host_open(h))
        return;
    load_world(h, world);
    host_state_plain(&a, "look:look@0.1.0", nullptr);
    host_name_module(&a, look);
    host_load(h, &a);
    host_run_frames(h, 1);
    change_world(h, world);
    host_run_frames(h, 1);
    host_close(h);
}
