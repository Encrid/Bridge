/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_plan.h"

static void set_room(plan_world_t *p)
{
    bridge_budget_t *b = &p->h.cfg.budget;

    p->h.cfg.track_changes = p->untracked ? BRIDGE_FALSE : BRIDGE_TRUE;
    b->sparse_sets = p->roomy ? 8 : 4;
    b->direct_indexed = p->roomy ? 8 : 4;
    b->references = p->roomy ? 1024 : 64;
    if (!p->roomy)
        return;
    b->entities = 512;
    b->tables = 512;
}

int plan_open(plan_world_t *p)
{
    host_init(&p->h, 0, nullptr);
    p->h.cfg.order = p->order;
    p->h.cfg.order_count = p->order_count;
    p->h.cfg.observer_passes = p->passes ? p->passes : 1;
    if (p->wide)
        set_room(p);
    p->h.cfg.budget.heap = 1 << 16;
    p->h.cfg.budget.types = 256;
    if (p->columns)
        p->h.cfg.budget.columns = p->columns;
    if (p->sets)
        p->h.cfg.budget.sparse_sets = p->sets;
    if (p->set)
        p->set(&p->h, p->ud);
    plan_forget();
    p->h.w = bridge_create(&p->h.cfg, plan_hear, nullptr);
    return (p->h.w ? 0 : 1);
}

void plan_close(plan_world_t *p)
{
    if (p->h.w)
        (void)bridge_destroy(p->h.w);
    p->h.w = nullptr;
}

static void state_module(bridge_artifact_t *a, const plan_module_t *m,
    const bridge_setting_t *s)
{
    if (m->guarded)
        host_state_guarded(a, m->identity, m->file);
    else
        host_state_plain(a, m->identity, nullptr);
    host_name_module(a, m->file);
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    a->cfg.spawns = 64;
    if (m->failures)
        a->cfg.max_system_failures = m->failures;
    a->cfg.settings = s;
    a->cfg.setting_count = 1;
    a->cfg.write = m->grants;
    a->cfg.write_count = m->grant_count;
    a->cfg.losses = m->losses;
    a->cfg.loss_count = m->loss_count ? m->loss_count : BRIDGE_NONE;
}

/* Loads, or reloads, module m with the statements of plan. Gives 0 if so. */
int plan_load(plan_world_t *p, const plan_t *plan, const plan_module_t *m)
{
    bridge_value_t items[PLAN_LINES];
    bridge_setting_list_t list = { BRIDGE_STRING, {}, plan->count, items };
    bridge_setting_t s = { "plan", BRIDGE_LIST, {}, { .l = &list } };
    bridge_artifact_t a;

    for (uint32_t i = 0; i < plan->count; i++)
        items[i].s = plan->lines[i];
    state_module(&a, m, &s);
    if (p->roomy) {
        a.cfg.spawns = PLAN_SPAWNS;
        a.cfg.spans = 1 << 17;
    }
    if (m->reload)
        return (bridge_reload(p->h.w, &a, 1));
    return (bridge_load(p->h.w, &a));
}

/* Gives the index of the type of a name in the list, or UINT32_MAX. */
uint32_t plan_find_type(bridge_world_t *w, const char *name)
{
    alignas(8) uint8_t room[4096];
    const bridge_description_t *d = (const void *)room;
    int count = bridge_count_types(w);

    for (int i = 0; i < count; i++)
        if (bridge_describe(w, nullptr, (uint32_t)i, (bridge_buffer_t){
            room, sizeof(room) }) > 0 && strlen(name)
            == d->declaration.name_len && !memcmp(name, room
                + d->declaration.name, d->declaration.name_len))
            return ((uint32_t)i);
    return (UINT32_MAX);
}
