/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "cases.h"

static const char *const COPIER_TYPES[] = {
    "copier:body_t", "copier:wheel_t", "copier:prefab", "copier:gpu_t",
    "copier:spark_t", "copier:dust_t", "copier:flag_t", "copier:smoke_t",
    "copier:ash_t"
};

static void load_thief(host_t *h)
{
    bridge_artifact_t a;

    test_state_guarded(&a, "thief:copier@0.1.0", "copier-thief");
    a.cfg.read = COPIER_TYPES;
    a.cfg.read_count = 9;
    host_load(h, &a);
}

static const char *set_budget(host_t *h)
{
    h->cfg.budget.references = 64;
    h->cfg.budget.sparse_sets = 3;
    h->cfg.budget.direct_indexed = 1;
    if (!strcmp(h->arg, "tables"))
        h->cfg.budget.tables = 4;
    if (!strcmp(h->arg, "columns"))
        h->cfg.budget.columns = 16700;
    if (!strcmp(h->arg, "copier-few"))
        h->cfg.budget.entities = 10;
    if (!strcmp(h->arg, "copier-few"))
        return ("copier-short");
    if (!strcmp(h->arg, "tables") || !strcmp(h->arg, "thief")
        || !strcmp(h->arg, "columns"))
        return ("copier");
    return (h->arg);
}

void test_copier(host_t *h)
{
    const char *file = set_budget(h);
    bridge_artifact_t a;

    if (host_open(h))
        return;
    test_state_guarded(&a, "copier:copier@0.1.0", file);
    a.cfg.spawns = strcmp(h->arg, "copier-none") ? 32 : BRIDGE_NONE;
    if (!strcmp(h->arg, "copier-few"))
        a.cfg.spawns = 8;
    if (!strcmp(h->arg, "copier-full"))
        a.cfg.spawns = 64;
    if (!strcmp(h->arg, "copier-full"))
        a.cfg.changes = 256;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_load(h, &a);
    if (!strcmp(h->arg, "thief"))
        load_thief(h);
    host_run_frames(h, 2);
    if (!strcmp(h->arg, "copier-lend"))
        host_reload(h, &a);
    host_run_frames(h, 1);
    host_close(h);
}
