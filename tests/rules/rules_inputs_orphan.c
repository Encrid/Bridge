/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUTS_OWN
#include "rules_plan.h"

constexpr uint32_t LINES = 32;
constexpr uint32_t GIVEN = 8;
constexpr uint32_t NAME = 128;
constexpr uint32_t BYTES = 4096;
constexpr int MODULES = 64;

/*
** A world whose module lets some of its types go. The lines of its plan that
** declare them are in goes, with the name and the size of each one.
*/
typedef struct {
    bridge_world_t *w;
    const bridge_artifact_t *was;
    const bridge_setting_list_t *plan;
    bool goes[LINES];
    char name[LINES][NAME];
    uint32_t size[LINES];
    uint32_t count;
} orphans_t;

static void hear_nothing(void *ud, const bridge_record_t *r)
{
    (void)ud;
    (void)r;
}

static const bridge_setting_list_t *find_plan(const bridge_artifact_t *a)
{
    const bridge_setting_list_t *plan = nullptr;

    for (uint32_t i = 0; a && a->cfg.settings && a->cfg.setting_count <= GIVEN
        && i < a->cfg.setting_count; i++)
        if (a->cfg.settings[i].kind == BRIDGE_LIST
            && !strcmp(a->cfg.settings[i].key, "plan"))
            plan = a->cfg.settings[i].v.l;
    return (plan && plan->count <= LINES ? plan : nullptr);
}

/* Whether a type of the plan has a field of the type of this name. */
static bool is_held(const bridge_setting_list_t *plan, const char *name)
{
    const char *bare = strchr(name, ':');
    char field[NAME + 2];
    bool held = false;

    (void)snprintf(field, sizeof(field), " %s ", bare ? bare + 1 : name);
    for (uint32_t i = 0; i < plan->count; i++)
        held |= plan->items[i].s[0] == 't' && strstr(plan->items[i].s, field);
    return (held);
}

/*
** Lets 1 of 2 types go that a field needs, and 1 of 4 others, if an entity can
** have them.
*/
static void draw(orphans_t *o, uint64_t digest)
{
    unsigned storage;

    for (uint32_t i = 0; i < o->plan->count; i++) {
        const char *line = o->plan->items[i].s;

        if (sscanf(line, "t %*u %u %u %*u %127s", &storage, &o->size[i],
            o->name[i]) != 3)
            continue;
        o->goes[i] = digest >> i & 1 && storage <= BRIDGE_DIRECT_INDEXED
            && o->size[i] <= BYTES && (digest >> (i + LINES) & 1
            || is_held(o->plan, o->name[i]));
        o->count += o->goes[i];
    }
}

/*
** Reloads the module with only its types. It finds those that go, or it does
** not name them, so they have no module.
*/
static bool leave(const orphans_t *o, bool finds)
{
    bridge_setting_t settings[GIVEN];
    bridge_value_t items[LINES];
    char found[LINES][NAME + 8];
    bridge_setting_list_t plan = *o->plan;
    bridge_artifact_t a = *o->was;

    plan.count = 0;
    plan.items = items;
    for (uint32_t i = 0; i < o->plan->count; i++) {
        const char *line = o->plan->items[i].s;

        (void)snprintf(found[i], sizeof(found[i]), "f %s 0", o->name[i]);
        if (!o->goes[i] && (line[0] == 't' || line[0] == 'p'))
            items[plan.count++].s = line;
        else if (o->goes[i] && finds)
            items[plan.count++].s = found[i];
    }
    memcpy(settings, a.cfg.settings, a.cfg.setting_count * sizeof(*settings));
    for (uint32_t i = 0; i < a.cfg.setting_count; i++)
        if (settings[i].kind == BRIDGE_LIST && !strcmp(settings[i].key,
            "plan"))
            settings[i].v.l = &plan;
    a.cfg.settings = settings;
    return (!bridge_reload(o->w, &a, 1));
}

/* An entity gets each type that goes, from the module that found it. */
static bool give(const orphans_t *o)
{
    alignas(8) static const uint8_t zero[BYTES];
    const char *const by = o->was->cfg.identity;
    uint64_t id;
    bool ok = !bridge_spawn(o->w, by, &id, 1);

    for (uint32_t i = 0; ok && i < o->plan->count; i++) {
        const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, o->goes[i]
            ? plan_find_type(o->w, o->name[i]) : 0, id, o->size[i] ? zero
            : nullptr };

        ok = !o->goes[i] || !bridge_write(o->w, by, &e, 1);
    }
    return (ok);
}

/* The modules of w, and the version of the module of a that was before. */
static bool load_all(bridge_world_t *w, const orphans_t *o)
{
    static bridge_module_info_t list[MODULES];
    const int n = bridge_list_modules(w, list, MODULES);
    bool ok = n >= 0 && n <= MODULES;

    for (int m = 0; ok && m < n; m++) {
        const bridge_artifact_t *a = strcmp(list[m].identity,
            o->was->cfg.identity) ? inputs_find_load(w, list[m].identity, 0)
            : o->was;

        ok = a && list[m].state == BRIDGE_RUNNING && !bridge_load(o->w, a);
        if (ok)
            inputs_tell_story(o->w, a, 1, false);
    }
    return (ok);
}

static void judge(const orphans_t *o, const bridge_artifact_t *a)
{
    int64_t len = 0;
    uint8_t *image;

    inputs_tell_story(o->w, a, 1, true);
    image = inputs_take(o->w, &len);
    if (!image || bridge_apply_image(o->w, image, (uint64_t)len))
        inputs_break("refuses its own image after a reload that takes types "
            "with no module", 1, 0);
    free(image);
    inputs_meet_peer(o->w);
}

/*
** After a reload, another world goes from the version before to this one by a
** way with orphans. The module finds some of its own types and gives them to an
** entity. In 3 of 4 worlds it then does not name them, so those that a field of
** another type needs have rows and no module. Then it is the new version, which
** declares them again or lets them end. The world is then as each other one
** after a reload: it takes its own image, and a new world takes it too. An empty
** table stays for 1 to 4 barriers.
**
** Such a world can refuse a step, for example a loss of the rows that it has
** and the first world did not have. Then it tells nothing.
*/
void inputs_leave_orphans(bridge_world_t *w, const bridge_artifact_t *a)
{
    const bridge_config_t *was = inputs_find_config(w);
    const uint64_t digest = inputs_get_digest();
    orphans_t o = { .was = was ? inputs_find_load(w, a->cfg.identity, 1)
        : nullptr };
    bridge_config_t cfg;

    o.plan = find_plan(o.was);
    if (o.plan)
        draw(&o, digest);
    if (!o.count)
        return;
    cfg = *was;
    cfg.table_keep = 1 + (digest >> LINES) % 4;
    o.w = bridge_create(&cfg, hear_nothing, nullptr);
    inputs_start_story(o.w, &cfg);
    if (o.w && load_all(w, &o) && leave(&o, true) && give(&o)
        && (!(digest >> 40 & 3) || leave(&o, false)) && !bridge_reload(o.w, a, 1))
        judge(&o, a);
    inputs_drop_story(o.w);
    if (o.w)
        (void)bridge_destroy(o.w);
}
