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

static void load_finder(host_t *h, const char *identity, const char *artifact)
{
    bridge_artifact_t a;

    host_state_guarded(&a, identity, artifact);
    a.cfg.spawns = 4;
    a.cfg.read = READ;
    a.cfg.read_count = 3;
    a.cfg.write = WRITE;
    a.cfg.write_count = 1;
    host_load(h, &a);
}

void test_say_found(host_t *h)
{
    bool bad = strcmp(h->arg, "found");

    load_finder(h, "finder:finder@0.1.0", bad ? "finder-bad" : "finder");
    if (bad)
        return;
    printf("ran %d, types %d\n", bridge_run_phase(h->w, "present"),
        bridge_count_types(h->w));
    printf("shown unloaded %d, types %d\n",
        bridge_unload(h->w, "shown:shown@0.1.0"), bridge_count_types(h->w));
    printf("finder unloaded %d, types %d\n",
        bridge_unload(h->w, "finder:finder@0.1.0"),
        bridge_count_types(h->w));
}

static void run_present(host_t *h)
{
    printf("ran %d\n", bridge_run_phase(h->w, "present"));
}

void test_say_found_late(host_t *h)
{
    bridge_artifact_t a;

    load_finder(h, "game:finder@0.1.0", "finder-late");
    run_present(h);
    host_state_guarded(&a, "game:kept@0.1.0", "kept-table");
    host_load(h, &a);
    run_present(h);
    run_present(h);
    printf("finder unloaded %d, types %d\n",
        bridge_unload(h->w, "game:finder@0.1.0"),
        bridge_count_types(h->w));
}

void test_say_found_twice(host_t *h)
{
    static const char ME[] = "finder:finder@0.1.0";
    bridge_edit_t toggle = { BRIDGE_EDIT_TOGGLE,
        test_find_type(h, "shown:Lit"), 1, nullptr };
    bridge_edit_t detach = { BRIDGE_EDIT_DETACH,
        test_find_type(h, "shown:Zone"), 1, nullptr };

    load_finder(h, ME, "finder-twice");
    run_present(h);
    run_present(h);
    printf("a reader toggles %d, an undeclared type %d\n",
        bridge_write(h->w, ME, &toggle, 1),
        bridge_write(h->w, ME, &detach, 1));
    printf("finder unloaded %d, types %d\n", bridge_unload(h->w, ME),
        bridge_count_types(h->w));
}
