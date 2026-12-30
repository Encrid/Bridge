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

constexpr uint32_t LINES = INPUTS_LONE;
constexpr uint32_t GIVEN = 8;
constexpr uint32_t NAME = 128;
constexpr uint32_t BYTES = 4096;
constexpr int MODULES = 64;
constexpr int SYSTEMS = 1024;
constexpr uint32_t GROUP = 8;
constexpr uint32_t LOSSES = 32;
constexpr uint32_t REFERENCES = LINES * BYTES / 8;
constexpr uint32_t COLUMNS = 1 << 16;

/*
** A world whose module lets some of its types go. The lines of its plan that
** declare them are in goes, with the name and the size of each one. The reload
** is of the modules of a, and was is the version before of one of them. The bit
** of a module of a is set in dropped if a reload that failed took its systems out
** of the first world. A module can write a singleton itself, before the last
** reload or from it on.
*/
typedef struct {
    bridge_world_t *w;
    const bridge_artifact_t *a;
    uint32_t modules;
    const bridge_artifact_t *was;
    const bridge_setting_list_t *plan;
    bool goes[LINES];
    bool lone[LINES];
    bool shared[LINES];
    unsigned align[LINES];
    char name[LINES][NAME];
    uint32_t size[LINES];
    uint32_t count;
    uint32_t singles;
    bool leaves;
    uint32_t dropped;
    bool writes[2][LINES];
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
** The actors of a plan that act in a way, where no phase runs, as bits:
** tests/modules/planned.h. The observers act from the first load on. At the last
** reload the new versions run their reload, and the old ones of the other
** modules run their shutdown. The instances of a module have 1 memory, so the
** shutdown of an old one can make the calls of the new plan.
*/
constexpr uint32_t WATCHES = 0x3c;
constexpr uint32_t RELOADS = 0xfc;
constexpr uint32_t ENDS = 0x80;

/*
** What became of each singleton that went, after the last reload of a way that is
** judged. Its value was read, with no module before the reload or with only a
** finder. Else its type ended, or another module declares it too, or a module
** writes it, or the new version has no number under a name of before.
*/
enum way_lone : uint32_t {
    LONE_READ, LONE_FOUND, LONE_ENDED, LONE_SHARED, LONE_WRITTEN, LONE_BARE,
    LONE_ENDS
};

/*
** The ways that began. Each one is judged, or Bridge refuses it for a reason
** that its page states. Those with no place are of a version before that cannot
** run with the orders of now: is_unfit. Those with no rows are of a module that
** has no spawns, or another module destroyed the entity, and no singleton goes in
** them. They do not count as judged. A reload that began none is counted by its
** reason.
*/
enum way_none : uint32_t {
    WAY_APART, WAY_NO_PLAN, WAY_NO_TYPE, WAY_SPARED, WAY_HELD, WAY_REASONS
};

static struct {
    uint32_t begun;
    uint32_t judged;
    uint32_t refused;
    uint32_t unfit;
    uint32_t bare;
    uint32_t lone[LONE_ENDS];
    uint32_t none[WAY_REASONS];
} ways;

/* Whether the seed of now began a way. */
static bool began;

/* Whether the way of now has a row of a type that goes, or a singleton. */
static bool filled;

/* Each part counts its own worlds with orphans. */
void inputs_open_orphans(void)
{
    ways = (typeof(ways)){};
}

/* No seed reads what another seed did. */
void inputs_start_orphans(void)
{
    began = false;
}

static void print_ways(const char *name)
{
    static const char *const NONE[WAY_REASONS] = { "that meet no new world",
        "of a module with no plan", "with no type that can go",
        "whose inputs keep each type", "with a module that stopped" };

    printf("%s: ways with orphans: %u began, %u judged, %u refused as the page "
        "says, %u with no place in the orders of now, %u with no rows\n", name,
        ways.begun, ways.judged, ways.refused, ways.unfit, ways.bare);
    printf("%s: singletons that went: %u read that had no module, %u read that "
        "had only a finder, %u ended, %u of another module too, %u not read as a "
        "module writes them, %u with no number to compare\n", name, ways.lone[LONE_READ],
        ways.lone[LONE_FOUND], ways.lone[LONE_ENDED], ways.lone[LONE_SHARED],
        ways.lone[LONE_WRITTEN], ways.lone[LONE_BARE]);
    printf("%s: reloads with no such way:", name);
    for (uint32_t i = 0; i < WAY_REASONS; i++)
        printf("%s %u %s", i ? "," : "", ways.none[i], NONE[i]);
    printf("\n");
}

/*
** Tells what became of the ways with orphans of a part, and why its other
** reloads began none. Gives whether one began, how many were judged, and how many
** singletons were read that had no module at the reload, or only a finder. With no
** name it prints nothing.
*/
bool inputs_tell_orphans(const char *name, uint64_t ended[3])
{
    if (name)
        print_ways(name);
    ended[0] = ways.judged;
    ended[1] = ways.lone[LONE_READ];
    ended[2] = ways.lone[LONE_FOUND];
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
** moves to a message, a module that waits for the type of an orphan starts at
** another place of the group, or observers that never end their chain leave
** changes that wait: docs/extern/bridge.h.md, *bridge_reload*.
*/
static bool refuse(const orphans_t *o, const char *law)
{
    if (has_ended(o) || strstr(heard, ", and is not moved to a message: ")
        || strstr(heard, "the observers of its barrier queued changes again")
        || (o->modules > 1 && (strstr(heard, " has another component layout "
            "here") || strstr(heard, " in the module and "))))
        return (false);
    printf("a world with orphans says: %s\n", heard);
    inputs_break(law, 1, 0);
    return (false);
}

/*
** A reload that failed took the systems of a module out of the first world. So
** that world can take orders and modules that the version before cannot run with.
** The load of all versions then says so, and it names a system of that module. A
** cycle names only 1 of its systems, so its text is taken for each such module. A
** cycle that is none, found only after such a reload, is red in levels and in
** failing: the new world of inputs_meet_peer refuses a module that runs.
*/
static bool is_unfit(const orphans_t *o)
{
    const bool cycle = strstr(heard, " would run before itself ");
    const bool pair = strstr(heard, ", and no pair orders them")
        || strstr(heard, " orders nothing: they run in ");
    bool unfit = cycle && o->dropped;
    char name[NAME + 2];

    for (uint32_t i = 0; pair && i < o->modules; i++) {
        const char *me = o->a[i].cfg.identity;

        (void)snprintf(name, sizeof(name), "'%.*s:", (int)strcspn(me, "@"), me);
        unfit |= o->dropped >> i & 1 && strstr(heard, name);
    }
    return (unfit);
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
** Lets 1 of 2 types go that a field needs, and 1 of 4 others, but no message.
** Until the seed began its first way, 1 type goes in any case. So a seed with a
** reload that can begin a way has one, whatever its inputs are, and it does the
** same alone and after other seeds. Gives how many types can go.
*/
static uint32_t draw(orphans_t *o, uint64_t digest)
{
    unsigned storage;
    uint32_t able = 0;
    uint32_t last = 0;

    for (uint32_t i = 0; i < o->plan->count; i++) {
        const char *line = o->plan->items[i].s;

        if (sscanf(line, "t %*u %u %u %u %127s", &storage, &o->size[i],
            &o->align[i], o->name[i]) != 4 || storage > BRIDGE_SINGLETON
            || o->size[i] > BYTES)
            continue;
        able++;
        last = i;
        o->lone[i] = storage == BRIDGE_SINGLETON;
        o->goes[i] = digest >> i & 1 && (digest >> (i + LINES) & 1
            || is_held(o->plan, o->name[i]));
        o->count += o->goes[i];
    }
    if (able && !o->count && !began) {
        o->goes[last] = true;
        o->count = 1;
    }
    for (uint32_t i = 0; i < o->plan->count; i++)
        o->singles += o->goes[i] && o->lone[i];
    return (able);
}

/*
** Whether the version in between declares a type that holds singleton i, so that
** one stays with no module. A module declares it only in its own namespace.
*/
static bool is_kept(const orphans_t *o, uint32_t i)
{
    const char *name = o->name[i];
    const char *bare = strchr(name, ':');

    return (o->goes[i] && o->lone[i] && o->leaves && o->size[i] && bare
        && !strncmp(o->was->cfg.identity, name, (size_t)(bare + 1 - name)));
}

/* The type of a table with a field of singleton i. */
static bool hold(const orphans_t *o, uint32_t i, char *line, size_t len)
{
    const char *name = o->name[i];

    if (is_kept(o, i))
        (void)snprintf(line, len, "t 1 %u %u %u %s_held { %s a; }",
            (uint32_t)BRIDGE_TABLE, o->size[i], o->align[i], name,
            strchr(name, ':') + 1);
    return (is_kept(o, i));
}

/*
** Reloads the module with only its types. It finds those that go, or it does
** not name them, so they have no module. A reload writes no setting, so the type
** of the settings can go too. No field goes, so it states no loss, also if the
** reload to this version stated some.
*/
static bool leave(const orphans_t *o, bool finds)
{
    bridge_setting_t settings[GIVEN];
    bridge_value_t items[2 * LINES];
    char found[LINES][NAME + 8];
    char held[LINES][2 * NAME + 64];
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
        if (hold(o, i, held[i], sizeof(held[i])))
            items[plan.count++].s = held[i];
    }
    memcpy(settings, a.cfg.settings, a.cfg.setting_count * sizeof(*settings));
    for (uint32_t i = 0; i < a.cfg.setting_count; i++)
        if (settings[i].kind == BRIDGE_LIST && !strcmp(settings[i].key,
            "plan"))
            settings[i].v.l = &plan;
    a.cfg.settings = settings;
    a.cfg.config = BRIDGE_NO_CONFIG;
    a.cfg.losses = nullptr;
    a.cfg.loss_count = BRIDGE_NONE;
    return (!bridge_reload(o->w, &a, 1));
}

/*
** How many types of the plan the entity has, of those that stay at a destroy if
** keep is 8, or of the other ones: the letter t of rules_plan.h. With goes, only
** those that go count.
*/
static uint32_t count_rows(const orphans_t *o, uint64_t id, uint32_t keep,
    bool goes)
{
    uint32_t rows = 0;
    unsigned sum = 0;
    int got;

    for (uint32_t i = 0; id && i < o->plan->count; i++) {
        if ((goes && !o->goes[i]) || o->lone[i] || sscanf(o->plan->items[i].s, "t %u",
            &sum) != 1 || (sum & 8) != keep)
            continue;
        got = bridge_read_value(o->w, id, plan_find_type(o->w, o->name[i]),
            (bridge_buffer_t){});
        rows += got == 1 || got == BRIDGE_READ_OFF;
    }
    return (rows);
}

/*
** An entity gets each type that goes, from the module that found it, and each
** singleton that goes gets a value. A module that states no spawns gives only
** those. Another module can destroy the entity before it has a type or after it.
** Then it is dead, or a husk with only types that stay, and Bridge skips each edit
** from there on. A host cannot tell a husk from a live entity with only such types:
** a skipped edit of that one is red in world, by the count of its model.
*/
static bool give(const orphans_t *o)
{
    alignas(8) static const uint8_t zero[BYTES];
    const char *const by = o->was->cfg.identity;
    const bool gives = o->was->cfg.spawns > 0;
    uint64_t id = 0;
    bool ok = !gives || !bridge_spawn(o->w, by, &id, 1);
    int got;

    for (uint32_t i = 0; ok && i < o->plan->count; i++) {
        const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, o->goes[i]
            ? plan_find_type(o->w, o->name[i]) : 0, id, o->size[i] ? zero
            : nullptr };

        if (o->goes[i] && o->lone[i]) {
            ok = inputs_give_lone(o->w, by, o->name[i], i);
        } else if (o->goes[i] && gives) {
            got = bridge_write(o->w, by, &e, 1);
            ok = !got || (got == BRIDGE_WRITE_SKIPPED
                && !count_rows(o, id, 0, false)
                && (count_rows(o, id, 8, false) || bridge_read_value(o->w, id,
                    e.type, (bridge_buffer_t){}) == BRIDGE_READ_DEAD));
        }
    }
    filled = o->singles || count_rows(o, id, 0, true)
        || count_rows(o, id, 8, true);
    return (ok);
}

/*
** The value of a singleton is not known once a module can write it: after is set
** from the last reload on. The type of one that ended is not in the world. Before
** the last reload, none ends that the version in between holds or finds.
*/
static enum way_lone judge_single(const orphans_t *o, uint32_t i, bool after)
{
    const bool there = plan_find_type(o->w, o->name[i]) != UINT32_MAX;
    uint32_t numbers;
    const bool written = o->writes[0][i] || (after && o->writes[1][i]);

    if (!there && !after && (is_kept(o, i) || !o->leaves))
        inputs_break("has a singleton that is held, and its type ended", 1, 0);
    if (there && written)
        return (LONE_WRITTEN);
    if (!inputs_judge_lone(o->w, o->name[i], i, &numbers))
        return (LONE_ENDED);
    if (!numbers)
        return (LONE_BARE);
    return (o->shared[i] ? LONE_SHARED : o->leaves ? LONE_READ : LONE_FOUND);
}

/* Counts what became of each singleton that goes. */
static void judge_singles(const orphans_t *o, bool after,
    uint32_t count[LONE_ENDS])
{
    for (uint32_t i = 0; i < o->plan->count; i++)
        if (o->goes[i] && o->lone[i])
            count[judge_single(o, i, after)]++;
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

/*
** The world takes its own image. A singleton that no module declares is in it with
** its value.
*/
static void take_own(const orphans_t *o, bool after, const char *law)
{
    uint32_t count[LONE_ENDS] = {};
    int64_t len = 0;
    uint8_t *image = inputs_take(o->w, &len);

    if (!image || bridge_apply_image(o->w, image, (uint64_t)len))
        inputs_break(law, 1, 0);
    free(image);
    judge_singles(o, after, count);
}

/* The steps of the way with orphans. The first world shows that each works. */
static bool walk(const orphans_t *o, bridge_world_t *w,
    const orphans_losses_t *l)
{
    uint32_t count[LONE_ENDS] = {};

    if (!o->w || !load_all(w, o)) {
        ways.unfit += is_unfit(o);
        if (is_unfit(o))
            return (false);
        return (refuse(o, "reloads, and one with orphans has no such module"));
    }
    if (!leave(o, true) || !give(o))
        return (refuse(o, "reloads, and one with orphans finds no type"));
    if (o->leaves && !leave(o, false))
        return (refuse(o, "reloads, and one with orphans leaves no type"));
    judge_singles(o, false, count);
    if (count[LONE_READ] + count[LONE_FOUND] + count[LONE_BARE])
        take_own(o, false, "refuses its own image with a singleton of no "
            "module");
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
    judge_singles(o, true, ways.lone);
    inputs_tell_story(o->w, o->a, o->modules, true);
    take_own(o, true, "refuses its own image after a reload that takes types "
        "with no module");
    ways.judged += filled;
    ways.bare += !filled;
    inputs_meet_peer(o->w, INPUTS_ORPHAN);
}

/* Whether a module beside that of the way declares a type that goes. */
static void find_shared(orphans_t *o, const bridge_setting_list_t *plan)
{
    char name[NAME];

    for (uint32_t k = 0; plan && k < plan->count; k++)
        for (uint32_t i = 0; sscanf(plan->items[k].s,
            "t %*u %*u %*u %*u %127s", name) == 1 && i < LINES; i++)
            o->shared[i] |= !strcmp(o->name[i], name);
}

/*
** Finds the singletons that a module can write in the way, before the last reload
** or from it on. No test module without a plan does it. The version of was has
** only its types in the way.
*/
static void find_writes(orphans_t *o, const bridge_setting_list_t *plan,
    const bridge_setting_list_t *old, bool again)
{
    for (uint32_t i = 0; i < o->plan->count; i++) {
        if (!o->goes[i] || !o->lone[i])
            continue;
        o->writes[again][i] |= inputs_writes_lone(plan, o->name[i], again
            ? RELOADS : WATCHES);
        o->writes[0][i] |= inputs_writes_lone(old, o->name[i], WATCHES);
        o->writes[1][i] |= inputs_writes_lone(old, o->name[i], WATCHES | ENDS);
    }
}

static bool has_system(bridge_world_t *w, const char *identity)
{
    static bridge_system_row_t list[SYSTEMS];
    const int n = bridge_list_systems(w, list, SYSTEMS);
    bool has = n < 0 || n > SYSTEMS;

    for (int i = 0; !has && i < n; i++)
        has = !strcmp(list[i].identity, identity);
    return (has);
}

/*
** The modules of a reload whose systems a failed reload took out of the world, as
** bits. Such a module is stopped. One that stopped by its failures has its systems
** in the schedule still.
*/
uint32_t inputs_find_dropped(bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count)
{
    static bridge_module_info_t list[MODULES];
    const int n = bridge_list_modules(w, list, MODULES);
    uint32_t dropped = 0;

    for (int m = 0; a && m < n && m < MODULES; m++)
        for (uint32_t i = 0; i < count && i < GROUP; i++)
            if (list[m].state != BRIDGE_RUNNING && a[i].cfg.identity
                && !strncmp(list[m].identity, a[i].cfg.identity,
                    strcspn(list[m].identity, "@") + 1)
                && !has_system(w, list[m].identity))
                dropped |= 1u << i;
    return (dropped);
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

    for (int m = 0; ok && m < n; m++) {
        const char *me = list[m].identity;
        const bridge_setting_list_t *plan = find_plan(inputs_find_load(w, me,
            0));
        const bool other = strcmp(me, o->was->cfg.identity);
        bool again = false;

        ok = list[m].state == BRIDGE_RUNNING;
        for (uint32_t i = 0; i < o->modules; i++)
            again |= !strcmp(o->a[i].cfg.identity, me);
        find_writes(o, plan, again && other ? find_plan(inputs_find_load(w, me,
            1)) : nullptr, again);
        if (other)
            find_shared(o, plan);
    }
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
** entity, or a value to a singleton. In 3 of 4 worlds it then does not name them,
** so those that a field of another type needs have rows or a value, and no
** module. Then it is the new version, which declares them again or lets them
** end. The world is then as each other one after a reload: it takes its own
** image, and a new world takes it too. An empty table stays for 1 to 4 barriers.
** The entity can need references or columns that the first world does not have,
** so this world has room for them. A singleton that goes is a field of a type that only
** the version in between declares, so it stays with its value until then.
**
** The rows that only this world has can lose fields. The text of the refusal
** names them, and the way starts again with these losses.
*/
void inputs_leave_orphans(bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count, uint32_t dropped)
{
    static orphans_losses_t l;
    const uint64_t digest = inputs_get_digest();
    const uint64_t way = digest * 0x9e3779b97f4a7c15ull >> 32;
    orphans_t o = { .a = a, .modules = count, .leaves = way >> 8 & 3,
        .dropped = dropped };
    enum way_none none = WAY_REASONS;
    bridge_config_t cfg;
    bool took = false;
    const uint32_t unfit = ways.unfit;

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
    began = true;
    ways.begun++;
    cfg.table_keep = 1 + (way & 3);
    cfg.budget.types += LINES;
    cfg.budget.references += cfg.budget.references > 0 ? REFERENCES : 0;
    if (cfg.budget.columns > 0 && cfg.budget.columns < COLUMNS)
        cfg.budget.columns += COLUMNS;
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
    ways.refused += !took && !lost[0] && ways.unfit == unfit;
    if (!took && lost[0])
        inputs_break("reloads, and one with orphans loses fields that its law "
            "does not read", l.used, LOSSES);
}
