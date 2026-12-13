/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_test.h"

static const char *const PHASES[] = { "update", "present" };

enum storage_test_end storage_test_split_live(storage_test_t *t)
{
    bridge_artifact_t a = storage_test_state(BUILT_DIR "/sliced"
        BUILT_SUFFIX, 16, 1 << 20, 1 << 20);

    t->cfg.phases = PHASES;
    t->cfg.phase_count = 2;
    t->w = bridge_create(&t->cfg, storage_test_hear_memory, t);
    if (!t->w)
        return (STORAGE_TEST_DONE);
    a.backend = "guarded";
    a.cfg.identity = "sliced:sliced@0.1.0";
    a.cfg.split = 3;
    if (bridge_load(t->w, &a))
        return (STORAGE_TEST_DONE);
    (void)bridge_run_phase(t->w, "update");
    (void)bridge_run_phase(t->w, "update");
    (void)bridge_run_phase(t->w, "present");
    (void)bridge_unload(t->w, a.cfg.identity);
    return (STORAGE_TEST_DONE);
}
