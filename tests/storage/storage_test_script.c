/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "storage_test.h"

static const char *const SCRIPT_PHASES[] = { "see", "seet", "see2", "writeb",
    "flip", "look", "skip", "idlet", "idlefail", "rows", "stray", "raw",
    "walk", "kept", "frame", "self", "xat", "orsee", "level" };

static char script_path[256];

bridge_artifact_t storage_test_script_module(void)
{
    bridge_artifact_t a = { .backend = "guarded", .bytes = script_path,
        .len = strlen(script_path) };

    a.cfg = (bridge_module_config_t){ .identity = STORAGE_TEST_MARKS,
        .scratch = 64 << 10, .abi = BRIDGE_ABI, .reloadable = BRIDGE_TRUE,
        .hot_reload = BRIDGE_TRUE, .pinned = BRIDGE_FALSE,
        .on_error = BRIDGE_SKIP, .max_system_failures = BRIDGE_NO_LIMIT,
        .work_limit = BRIDGE_NO_LIMIT, .memory_limit = BRIDGE_NO_LIMIT,
        .element_limit = BRIDGE_NO_LIMIT, .init_timeout = BRIDGE_NO_LIMIT,
        .reload_timeout = BRIDGE_NO_LIMIT, .shutdown_timeout = BRIDGE_NO_LIMIT,
        .log_ring = 256 * 32, .spans = 1 << 20, .log_level = BRIDGE_INFO,
        .spawns = 4, .persistent = 64, .changes = 1 << 20,
        .loss_count = BRIDGE_NONE, .config = BRIDGE_NO_CONFIG };
    return (a);
}

static int open_marks(storage_test_t *t, const char *file, size_t len)
{
    bridge_artifact_t a;

    (void)snprintf(script_path, sizeof(script_path), "%s/%.*s%s", BUILT_DIR,
        (int)len, file, BUILT_SUFFIX);
    t->cfg.phases = SCRIPT_PHASES;
    t->cfg.phase_count = sizeof(SCRIPT_PHASES) / sizeof(*SCRIPT_PHASES);
    t->cfg.track_changes = BRIDGE_TRUE;
    t->cfg.profile = BRIDGE_TRUE;
    t->cfg.validate = BRIDGE_TRUE;
    t->cfg.budget.direct_indexed = 1;
    t->w = bridge_create(&t->cfg, storage_test_hear, t);
    if (!t->w)
        return (printf("FAIL: bridge_create\n"), 1);
    a = storage_test_script_module();
    if (bridge_load(t->w, &a))
        return (printf("%s: not loaded\n", STORAGE_TEST_MARKS), 1);
    return (0);
}

static void run_step(storage_test_t *t, const char *step, size_t len)
{
    char name[32];

    (void)snprintf(name, sizeof(name), "%.*s", (int)len, step);
    if (!storage_test_script_host(t, name)
        && !storage_test_script_world(t, name)
        && !storage_test_script_kept(t, name)
        && !storage_test_script_switch(t, name))
        storage_test_run(t, name);
}

enum storage_test_end storage_test_script(storage_test_t *t)
{
    const char *at = t->more ? strchr(t->more, '/') : nullptr;
    size_t len;

    if (!at || open_marks(t, t->more, (size_t)(at - t->more)))
        return (STORAGE_TEST_DONE);
    while (*at++) {
        len = strcspn(at, ",");
        run_step(t, at, len);
        at += len;
    }
    return (STORAGE_TEST_DONE);
}
