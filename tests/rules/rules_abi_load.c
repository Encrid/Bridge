/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_abi.h"

static const char *const ABI_THING[1] = { "other:Thing" };

typedef struct {
    bridge_setting_t s[ABI_SETTINGS];
    bridge_setting_list_t lists[ABI_SETTINGS];
    bridge_value_t values[ABI_SETTINGS][ABI_BYTES];
    char keys[ABI_SETTINGS][4];
    uint32_t count;
} abi_given_t;

static void give(abi_given_t *g, const int64_t *ints, uint32_t n)
{
    uint32_t k = g->count++;

    for (uint32_t i = 0; i < n; i++)
        g->values[k][i].i = ints[i];
    g->lists[k] = (bridge_setting_list_t){ .item = BRIDGE_INT, .count = n,
        .items = g->values[k] };
    g->s[k] = (bridge_setting_t){ .key = g->keys[k], .kind = BRIDGE_LIST };
    g->s[k].v.l = &g->lists[k];
}

/* Gives each step as the list s<n>, and each blob as the list b<n>. */
static void give_plan(abi_given_t *g, const abi_plan_t *p)
{
    int64_t bytes[ABI_BYTES];

    g->count = 0;
    for (uint32_t i = 0; i < p->step_count; i++) {
        snprintf(g->keys[g->count], sizeof(g->keys[0]), "s%u", i);
        give(g, p->steps[i].words, p->steps[i].count);
    }
    for (uint32_t i = 0; i < p->blob_count; i++) {
        for (uint32_t k = 0; k < p->blob_len[i]; k++)
            bytes[k] = p->blobs[i][k];
        snprintf(g->keys[g->count], sizeof(g->keys[0]), "b%u", i);
        give(g, bytes, p->blob_len[i]);
    }
}

/*
** Loads the module scripted, which runs the steps of the plan. One that insists
** goes on after a refused call.
*/
int abi_load(abi_world_t *x, const abi_plan_t *p, const char *identity)
{
    static abi_given_t g;
    bridge_artifact_t a;

    give_plan(&g, p);
    host_state_plain(&a, identity, nullptr);
    host_name_module(&a, p->insists ? "scripted-insists" : "scripted");
    a.cfg.scratch = ABI_SCRATCH;
    a.cfg.persistent = p->persistent;
    a.cfg.spawns = p->spawns;
    if (p->changes)
        a.cfg.changes = p->changes;
    a.cfg.read = p->writes ? nullptr : ABI_THING;
    a.cfg.read_count = p->writes ? 0 : 1;
    a.cfg.write = p->writes ? ABI_THING : nullptr;
    a.cfg.write_count = p->writes ? 1 : 0;
    a.cfg.settings = g.s;
    a.cfg.setting_count = g.count;
    return (bridge_load(x->h.w, &a));
}
