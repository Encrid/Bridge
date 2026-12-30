/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_plan.h"

/*
** The worlds of the plans hold at most 18 tables. An image costs time for each
** table of the budget, so only a vast world has many more than it uses.
*/
constexpr uint32_t TABLES[2] = { 64, 512 };

constexpr uint32_t HELD = 16;

plan_room_t plan_room;

const char *const plan_who[2] = { "pa:one@0.1.0", "pb:two@0.1.0" };

static const char FILLER[] = "zz:far@0.1.0";

static struct {
    char path[256];
    void *library;
} held[HELD];
static uint32_t held_count;

/* A world of a vast seed opens and closes each library by itself. */
static void hold(const char *path)
{
    uint32_t i = 0;

    while (i < held_count && strcmp(held[i].path, path))
        i++;
    if (plan_room.vast || i < held_count || i == HELD)
        return;
    snprintf(held[i].path, sizeof(held[i].path), "%s", path);
    held[held_count++].library = host_hold_library(path);
}

void plan_drop_libraries(void)
{
    while (held_count)
        host_drop_library(held[--held_count].library);
}

/* The modules of the plans keep their memory in a slot, or take it back. */
void plan_turn_libraries(enum plan_slot slot, bool back)
{
    static const char *const FILES[] = { "planned", "planned-two",
        "planned-three", "planned-four", "planned-five", "sliced-get",
        "sliced-keep", "shown", "queued" };
    bridge_artifact_t a;

    for (size_t i = 0; i < sizeof(FILES) / sizeof(*FILES); i++) {
        host_name_module(&a, FILES[i]);
        host_turn_library(a.bytes, slot, back);
    }
}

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
    b->tables = TABLES[plan_room.vast];
}

/* A world that takes a seed has no module yet, so no types come first in it. */
int plan_open_seeded(plan_world_t *p)
{
    const bool far = plan_room.far;
    int refused;

    plan_room.far = false;
    refused = plan_open(p);
    plan_room.far = far;
    return (refused);
}

/* Gives the ids of the first word of a set of types to a module of no use. */
static int fill_types(plan_world_t *p)
{
    bridge_artifact_t a;

    if (!plan_room.far)
        return (0);
    host_state_plain(&a, FILLER, nullptr);
    host_name_module(&a, "filler");
    hold(a.bytes);
    a.cfg.spans = (1 << 17) + 256ll * p->h.cfg.budget.tables;
    a.cfg.settings = nullptr;
    a.cfg.setting_count = 0;
    if (bridge_load(p->h.w, &a))
        return (1);
    p->filled = plan_room.leaves;
    plan_forget();
    return (0);
}

/* The types of the first plan keep their ids, when those before them go. */
int plan_leave(plan_world_t *p)
{
    const bool filled = p->filled;

    p->filled = false;
    return (filled && bridge_unload(p->h.w, FILLER));
}

int plan_open(plan_world_t *p)
{
    bridge_artifact_t planned;

    if (!p->held) {
        host_name_module(&planned, "planned");
        p->held = host_hold_library(planned.bytes);
    }
    plan_room.all += p->wide && p->roomy;
    plan_room.wide += p->wide && p->roomy && plan_room.vast;
    host_init(&p->h);
    plan_heard.full[0] = '\0';
    p->h.cfg.order = p->order;
    p->h.cfg.order_count = p->order_count;
    p->h.cfg.observer_passes = p->passes ? p->passes : 1;
    if (inputs_moves() && !p->untracked)
        p->h.cfg.track_changes = BRIDGE_TRUE;
    if (p->wide)
        set_room(p);
    p->h.cfg.budget.heap = 1 << 16;
    p->h.cfg.budget.types = 256;
    if (p->columns)
        p->h.cfg.budget.columns = p->columns;
    if (p->sets)
        p->h.cfg.budget.sparse_sets = p->sets;
    if (p->gap)
        p->h.cfg.failure_gap = p->gap;
    if (p->profile)
        p->h.cfg.profile = BRIDGE_TRUE;
    p->h.cfg.clock = p->clock;
    if (p->set)
        p->set(&p->h, p->ud);
    for (uint32_t i = 0; i < 2; i++)
        hold(p->h.backends[i].library);
    plan_forget();
    p->h.w = bridge_create(&p->h.cfg, plan_hear, nullptr);
    return (!p->h.w || bridge_set_trace(p->h.w, plan_trace, p)
        || fill_types(p));
}

void plan_close(plan_world_t *p)
{
    if (p->h.w)
        (void)bridge_destroy(p->h.w);
    p->h.w = nullptr;
    host_drop_library(p->held);
    p->held = nullptr;
}

static void state_module(bridge_artifact_t *a, const plan_module_t *m,
    const bridge_setting_t *s)
{
    if (m->guarded || m->split > 1)
        host_state_guarded(a, m->identity, m->file);
    else
        host_state_plain(a, m->identity, nullptr);
    host_name_module(a, m->file);
    hold(a->bytes);
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    a->cfg.spawns = 64;
    a->cfg.split = m->split;
    a->cfg.pinned = m->pinned ? BRIDGE_TRUE : BRIDGE_FALSE;
    if (m->spawns)
        a->cfg.spawns = m->spawns;
    if (m->failures)
        a->cfg.max_system_failures = m->failures;
    a->cfg.settings = s;
    a->cfg.setting_count = 1;
    if (m->settings) {
        a->cfg.settings = m->settings;
        a->cfg.setting_count = m->setting_count;
    }
    if (m->config)
        a->cfg.config = m->config;
    if (m->fails)
        a->cfg.on_error = BRIDGE_FAIL;
    a->cfg.read = m->reads;
    a->cfg.read_count = m->read_count;
    a->cfg.write = m->grants;
    a->cfg.write_count = m->grant_count;
    a->cfg.losses = m->losses;
    a->cfg.loss_count = m->loss_count ? m->loss_count : BRIDGE_NONE;
    if (m->state)
        m->state(&a->cfg, m->ud);
}

void plan_state(plan_stated_t *s, const plan_world_t *p, const plan_t *plan,
    const plan_module_t *m)
{
    s->list = (bridge_setting_list_t){ BRIDGE_STRING, {}, plan->count,
        s->items };
    s->s = (bridge_setting_t){ "plan", BRIDGE_LIST, {}, { .l = &s->list } };
    for (uint32_t i = 0; i < plan->count; i++)
        s->items[i].s = plan->lines[i];
    state_module(&s->a, m, &s->s);
    if (p->roomy) {
        s->a.cfg.spawns = m->spawns ? m->spawns : PLAN_SPAWNS;
        s->a.cfg.spans = 1 << 17;
    }
}

/* Loads, or reloads, module m with the statements of plan. Gives 0 if so. */
int plan_load(plan_world_t *p, const plan_t *plan, const plan_module_t *m)
{
    plan_stated_t s;

    plan_state(&s, p, plan, m);
    if (m->reload)
        return (bridge_reload(p->h.w, &s.a, 1));
    return (bridge_load(p->h.w, &s.a) || plan_leave(p));
}

plan_module_t plan_pair(uint32_t i, bool next)
{
    static const char *const FILES[2][2] = { { "planned", "planned-two" },
        { "planned-three", "planned-four" } };

    return ((plan_module_t){ .identity = plan_who[i], .file = FILES[next][i],
        .reload = next, .guarded = true });
}

/* Reloads 1 or 2 modules in 1 list, each with its plan. */
int plan_reload(plan_world_t *p, const plan_t *plan, const plan_module_t *m,
    uint32_t count)
{
    static plan_stated_t made[2];
    bridge_artifact_t a[2];

    for (uint32_t i = 0; i < count; i++) {
        plan_state(&made[i], p, &plan[i], &m[i]);
        a[i] = made[i].a;
    }
    return (bridge_reload(p->h.w, a, count));
}

/* Opens world i of 2 that are the same: 1 module, and count new entities. */
bool plan_open_one(plan_world_t *w, uint32_t i, const plan_t *p, uint64_t *ids,
    uint32_t count)
{
    const plan_module_t m = { .identity = plan_who[0], .file = i
        ? "planned-two" : "planned" };

    return (!plan_open(w) && !plan_load(w, p, &m) && (!count
        || !bridge_spawn(w->h.w, m.identity, ids, count)));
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

/* Whether the world has a module of this identity that is stopped. */
bool plan_is_stopped(bridge_world_t *w, const char *identity)
{
    bridge_module_info_t at[4] = {};
    const int n = bridge_list_modules(w, at, 4);
    bool is = false;

    for (int i = 0; i < n && i < 4; i++)
        is |= at[i].state == BRIDGE_STOPPED && !strcmp(at[i].identity,
            identity);
    return (is);
}
