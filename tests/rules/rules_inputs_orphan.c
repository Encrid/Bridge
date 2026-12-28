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
constexpr uint32_t GROUP = 8;
constexpr uint32_t LOSSES = 32;
constexpr uint32_t REFERENCES = LINES * BYTES / 8;

/*
** A world whose module lets some of its types go. The lines of its plan that
** declare them are in goes, with the name and the size of each one. The reload
** is of the modules of a, and was is the version before of one of them.
*/
typedef struct {
    bridge_world_t *w;
    const bridge_artifact_t *a;
    uint32_t modules;
    const bridge_artifact_t *was;
    const bridge_setting_list_t *plan;
    bool goes[LINES];
    char name[LINES][NAME];
    uint32_t size[LINES];
    uint32_t count;
    bool leaves;
} orphans_t;

/* The names in each text of a loss, which are the losses of its module. */
typedef struct {
    char text[LOSSES][NAME];
    const char *names[GROUP][LOSSES];
    uint32_t count[GROUP];
    uint32_t used;
} orphans_losses_t;

static char heard[1024];
static char lost[1024];

/*
** The ways that began. Each one is judged, or Bridge refuses it for a reason
** that its page states. Those with no rows are of a module that has no spawns.
** A reload that began none is counted by its reason.
*/
enum way_none : uint32_t {
    WAY_APART, WAY_NO_PLAN, WAY_NO_TYPE, WAY_SPARED, WAY_HELD, WAY_REASONS
};

static struct {
    uint32_t begun;
    uint32_t judged;
    uint32_t refused;
    uint32_t bare;
    uint32_t none[WAY_REASONS];
} ways;

/* Each part counts its own worlds with orphans. */
void inputs_open_orphans(void)
{
    ways = (typeof(ways)){};
}

/*
** Tells what became of the ways with orphans of a part, and why its other
** reloads began none. Gives whether one began, and how many were judged.
*/
bool inputs_tell_orphans(const char *name, uint64_t *ended)
{
    static const char *const NONE[WAY_REASONS] = { "that meet no new world",
        "of a module with no plan", "with no type that can go",
        "whose inputs keep each type", "with a module that stopped" };

    printf("%s: ways with orphans: %u began, %u judged, %u refused as the page "
        "says, %u with no rows\n", name, ways.begun, ways.judged, ways.refused,
        ways.bare);
    printf("%s: reloads with no such way:", name);
    for (uint32_t i = 0; i < WAY_REASONS; i++)
        printf("%s %u %s", i ? "," : "", ways.none[i], NONE[i]);
    printf("\n");
    *ended = ways.judged;
    return (ways.begun != 0);
}

static void hear(void *ud, const bridge_record_t *r)
{
    (void)ud;
    if (r->level == BRIDGE_ERR)
        (void)snprintf(heard, sizeof(heard), "%s", r->text);
    if (strstr(r->text, " rows would lose "))
        (void)snprintf(lost, sizeof(lost), "%s", r->text);
    if (!strncmp(r->text, "strange memory", 14))
        inputs_break("reloads, and one with orphans shows a wrong place", 1,
            0);
}

/*
** The type that a field needs is not in the world: nothing held it, so it ended.
*/
static bool has_ended(const orphans_t *o)
{
    char name[2 * NAME];

    return (plan_read_missing(heard, name, sizeof(name))
        && plan_find_type(o->w, name) == UINT32_MAX);
}

/*
** The first world took each step. One with orphans can refuse a step for these
** reasons only: a field needs a type that ended, a type that has rows only here
** moves to a message, or a module that waits for the type of an orphan starts at
** another place of the group: docs/extern/bridge.h.md, *bridge_reload*.
*/
static bool refuse(const orphans_t *o, const char *law)
{
    if (has_ended(o) || strstr(heard, ", and is not moved to a message: ")
        || (o->modules > 1 && (strstr(heard, " has another component layout "
            "here") || strstr(heard, " in the module and "))))
        return (false);
    printf("a world with orphans says: %s\n", heard);
    inputs_break(law, 1, 0);
    return (false);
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
** have them. Until the part began its first way, 1 type goes in any case. So a part
** with a reload that can begin a way has one, whatever its inputs are. Gives how
** many types can go.
*/
static uint32_t draw(orphans_t *o, uint64_t digest)
{
    unsigned storage;
    uint32_t able = 0;
    uint32_t last = 0;

    for (uint32_t i = 0; i < o->plan->count; i++) {
        const char *line = o->plan->items[i].s;

        if (sscanf(line, "t %*u %u %u %*u %127s", &storage, &o->size[i],
            o->name[i]) != 3 || storage > BRIDGE_DIRECT_INDEXED
            || o->size[i] > BYTES)
            continue;
        able++;
        last = i;
        o->goes[i] = digest >> i & 1 && (digest >> (i + LINES) & 1
            || is_held(o->plan, o->name[i]));
        o->count += o->goes[i];
    }
    if (able && !o->count && !ways.begun) {
        o->goes[last] = true;
        o->count = 1;
    }
    return (able);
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

/*
** An entity gets each type that goes, from the module that found it. A module
** that states no spawns gives nothing.
*/
static bool give(const orphans_t *o)
{
    alignas(8) static const uint8_t zero[BYTES];
    const char *const by = o->was->cfg.identity;
    const bool gives = o->was->cfg.spawns > 0;
    uint64_t id;
    bool ok = !gives || !bridge_spawn(o->w, by, &id, 1);

    for (uint32_t i = 0; gives && ok && i < o->plan->count; i++) {
        const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, o->goes[i]
            ? plan_find_type(o->w, o->name[i]) : 0, id, o->size[i] ? zero
            : nullptr };

        ok = !o->goes[i] || !bridge_write(o->w, by, &e, 1);
    }
    return (ok);
}

/* The modules of w, and those of the reload with their version before. */
static bool load_all(bridge_world_t *w, const orphans_t *o)
{
    static bridge_module_info_t list[MODULES];
    const int n = bridge_list_modules(w, list, MODULES);
    bool ok = true;

    for (int m = 0; ok && m < n; m++) {
        const bridge_artifact_t *a;
        uint32_t back = 0;

        for (uint32_t i = 0; i < o->modules; i++)
            back |= !strcmp(o->a[i].cfg.identity, list[m].identity);
        a = inputs_find_load(w, list[m].identity, back);
        ok = a && !bridge_load(o->w, a);
        if (ok)
            inputs_tell_story(o->w, a, 1, false);
    }
    return (ok);
}

/* The reload of the first world, with the losses of the rows of this one. */
static bool reload(const orphans_t *o, const orphans_losses_t *l)
{
    bridge_artifact_t a[GROUP];

    for (uint32_t i = 0; i < o->modules; i++) {
        a[i] = o->a[i];
        a[i].cfg.losses = l->count[i] ? l->names[i] : nullptr;
        a[i].cfg.loss_count = l->count[i] ? l->count[i] : BRIDGE_NONE;
    }
    return (!bridge_reload(o->w, a, o->modules));
}

/* The steps of the way with orphans. The first world shows that each works. */
static bool walk(const orphans_t *o, bridge_world_t *w,
    const orphans_losses_t *l)
{
    if (!o->w || !load_all(w, o))
        return (refuse(o, "reloads, and one with orphans has no such module"));
    if (!leave(o, true) || !give(o))
        return (refuse(o, "reloads, and one with orphans finds no type"));
    if (o->leaves && !leave(o, false))
        return (refuse(o, "reloads, and one with orphans leaves no type"));
    return (reload(o, l) || (!lost[0] && refuse(o, "reloads, and one with "
        "orphans does not")));
}

/* Adds the names of the last text of a loss to those of its module. */
static bool read_losses(const orphans_t *o, orphans_losses_t *l)
{
    const char *at = strstr(lost, " rows would lose '");
    const char *end = at ? strstr(at, ". A reload that accepts") : nullptr;
    const uint32_t was = l->used;
    uint32_t i = 0;
    int len = 0;

    while (i < o->modules && !strstr(lost, o->a[i].cfg.identity))
        i++;
    at = end && i < o->modules ? strchr(at, '\'') : end;
    while (at < end && l->used < LOSSES && sscanf(at, "'%127[^']'%n",
        l->text[l->used], &len) == 1) {
        l->names[i][l->count[i]++] = l->text[l->used++];
        at += len + 2;
    }
    return (l->used > was);
}

static void judge(const orphans_t *o)
{
    int64_t len = 0;
    uint8_t *image;

    inputs_tell_story(o->w, o->a, o->modules, true);
    image = inputs_take(o->w, &len);
    if (!image || bridge_apply_image(o->w, image, (uint64_t)len))
        inputs_break("refuses its own image after a reload that takes types "
            "with no module", 1, 0);
    free(image);
    ways.judged++;
    inputs_meet_peer(o->w, true);
}

/*
** A module that stopped has no system in its world, and no other world can do
** that. A version that finds a type needs a module that holds it.
*/
static bool can_walk(bridge_world_t *w, orphans_t *o)
{
    static bridge_module_info_t list[MODULES];
    const int n = bridge_list_modules(w, list, MODULES);
    bool ok = n > 0 && n <= MODULES;

    for (int m = 0; ok && m < n; m++)
        ok = list[m].state == BRIDGE_RUNNING;
    for (uint32_t i = 0; ok && i < o->modules; i++) {
        const bridge_setting_list_t *plan = find_plan(&o->a[i]);

        for (uint32_t k = 0; plan && k < plan->count; k++)
            o->leaves &= plan->items[k].s[0] != 'f'
                && plan->items[k].s[0] != 'g';
    }
    return (ok);
}

/*
** After a reload, another world goes from the version before to this one by a
** way with orphans. The module finds some of its own types and gives them to an
** entity. In 3 of 4 worlds it then does not name them, so those that a field of
** another type needs have rows and no module. Then it is the new version, which
** declares them again or lets them end. The world is then as each other one
** after a reload: it takes its own image, and a new world takes it too. An empty
** table stays for 1 to 4 barriers. The entity can need references that the first
** world does not have, so this world has room for them.
**
** The rows that only this world has can lose fields. The text of the refusal
** names them, and the way starts again with these losses.
*/
void inputs_leave_orphans(bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count)
{
    static orphans_losses_t l;
    const uint64_t digest = inputs_get_digest();
    const uint64_t way = digest * 0x9e3779b97f4a7c15ull >> 32;
    orphans_t o = { .a = a, .modules = count, .leaves = way >> 8 & 3 };
    enum way_none none = WAY_REASONS;
    bridge_config_t cfg;
    bool took = false;

    if (!count || count > GROUP || !inputs_read_config(w, &cfg)) {
        ways.none[WAY_APART]++;
        return;
    }
    o.was = inputs_find_load(w, a[(way >> 16) % count].cfg.identity, 1);
    o.plan = find_plan(o.was);
    if (!o.plan)
        none = WAY_NO_PLAN;
    else if (!draw(&o, digest))
        none = WAY_NO_TYPE;
    else if (!o.count)
        none = WAY_SPARED;
    else if (!can_walk(w, &o))
        none = WAY_HELD;
    if (none < WAY_REASONS) {
        ways.none[none]++;
        return;
    }
    ways.begun++;
    ways.bare += o.was->cfg.spawns <= 0;
    cfg.table_keep = 1 + (way & 3);
    cfg.budget.references += cfg.budget.references > 0 ? REFERENCES : 0;
    l = (orphans_losses_t){};
    do {
        heard[0] = lost[0] = '\0';
        o.w = bridge_create(&cfg, hear, nullptr);
        inputs_start_story(o.w, &cfg);
        took = walk(&o, w, &l);
        if (took)
            judge(&o);
        inputs_drop_story(o.w);
        if (o.w)
            (void)bridge_destroy(o.w);
    } while (!took && lost[0] && read_losses(&o, &l));
    ways.refused += !took && !lost[0];
    if (!took && lost[0])
        inputs_break("reloads, and one with orphans loses fields that its law "
            "does not read", l.used, LOSSES);
}
