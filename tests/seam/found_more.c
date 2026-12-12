/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char *const READ[3] = { "shown:Cell", "shown:Lit",
    "game:Position" };
static const char *const WRITE[1] = { "shown:Pos" };
static const char ME[] = "game:finder@0.1.0";

static bridge_artifact_t load_finder(host_t *h, const char *artifact)
{
    bridge_artifact_t a;

    host_state_guarded(&a, ME, artifact);
    a.cfg.spawns = 4;
    a.cfg.read = READ;
    a.cfg.read_count = 3;
    a.cfg.write = WRITE;
    a.cfg.write_count = 1;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_load(h, &a);
    return (a);
}

static void load_kept(host_t *h)
{
    bridge_artifact_t a;

    host_state_guarded(&a, "game:kept@0.1.0", "kept-table");
    host_load(h, &a);
    printf("types %d\n", bridge_count_types(h->w));
}

void test_say_found_reload(host_t *h)
{
    bridge_artifact_t a;

    load_kept(h);
    a = load_finder(h, "finder_reload");
    if (!strcmp(h->arg, "found-reload"))
        printf("reload %d\n", bridge_reload(h->w, &a, 1));
    else
        printf("ran %d\n", bridge_run_phase(h->w, "present"));
}

static void attach_pos(host_t *h)
{
    static const int32_t pos[2] = { 5, 5 };
    uint64_t id = 0;
    bridge_edit_t edit = { BRIDGE_EDIT_ATTACH,
        test_find_type(h, "shown:Pos"), 0, pos };

    printf("spawned %d\n", bridge_spawn(h->w, ME, &id, 1));
    edit.id = id;
    printf("attached %d\n", bridge_write(h->w, ME, &edit, 1));
}

void test_say_found_pending(host_t *h)
{
    (void)load_finder(h, !strcmp(h->arg, "found-pending") ? "finder-heard"
        : "finder_reload");
    load_kept(h);
    attach_pos(h);
    printf("kept unloaded %d, types %d\n",
        bridge_unload(h->w, "game:kept@0.1.0"), bridge_count_types(h->w));
    printf("ran %d\n", bridge_run_phase(h->w, "present"));
    printf("finder unloaded %d, types %d\n", bridge_unload(h->w, ME),
        bridge_count_types(h->w));
}
