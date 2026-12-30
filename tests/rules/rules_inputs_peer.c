/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUTS_OWN
#include "bridge_abi.h"
#include "rules_inputs_copy.h"
#include "rules_plan.h"

constexpr uint32_t WORLDS = 16;
constexpr uint32_t LOADS = 64;
constexpr uint64_t KEPT_BYTES = 1 << 16;
constexpr uint32_t DESCRIBED = 1 << 20;

/* What became of a new world after a reload. */
enum peer_end { PEER_SAME, PEER_STOPPED, PEER_EARLY, PEER_MORE, PEER_ENDS };

/* What the host handed to a world: its config, and each module that it took. */
static struct {
    const void *w;
    const bridge_config_t *cfg;
    const bridge_order_t *order;
    uint32_t order_count;
    inputs_block_t *copies;
    const bridge_artifact_t *loads[LOADS];
    uint32_t count;
} stories[WORLDS];

static bridge_module_info_t list[INPUTS_MODULES];
static uint32_t ends[INPUTS_METS][PEER_ENDS];
static char said[512];
static bool off;

/* Each part counts its own new worlds. */
void inputs_open_peers(void)
{
    memset(ends, 0, sizeof(ends));
    inputs_tell_since(nullptr);
    inputs_open_orphans();
}

/*
** Tells what became of the new worlds of a part, after its own reloads and
** after those of a world with orphans: rules_inputs_orphan.c. Gives whether the
** part reloads, and how many new worlds then took the image: the first count is
** of its own reloads, and the second one of the ways with orphans. With no name
** it prints nothing.
*/
bool inputs_tell_peers(const char *name, uint64_t same[2])
{
    static const char *const OF[INPUTS_METS] = { "a reload",
        "a way with orphans", "a refused reload" };
    uint32_t all = 0;

    for (uint32_t i = 0; name && i < INPUTS_METS; i++)
        printf("%s: new worlds after %s: %u take the image, %u have a stopped "
            "module, %u cannot load one so early, %u lack a type\n", name,
            OF[i], ends[i][PEER_SAME], ends[i][PEER_STOPPED],
            ends[i][PEER_EARLY], ends[i][PEER_MORE]);
    if (name)
        inputs_tell_since(name);
    for (uint32_t k = 0; k < PEER_ENDS; k++)
        all += ends[INPUTS_NEW][k];
    same[0] = ends[INPUTS_NEW][PEER_SAME];
    same[1] = ends[INPUTS_ORPHAN][PEER_SAME];
    return (all != 0);
}

static uint32_t find_story(const bridge_world_t *w)
{
    uint32_t i = 0;

    while (i < WORLDS && stories[i].w != w)
        i++;
    return (i);
}

void inputs_drop_story(const bridge_world_t *w)
{
    const uint32_t i = w ? find_story(w) : WORLDS;

    if (i == WORLDS)
        return;
    inputs_spoil(&stories[i].copies);
    memset(&stories[i], 0, sizeof(stories[i]));
}

/* A world with a list that no copy holds has no story: rules_inputs_copy.c. */
void inputs_start_story(const bridge_world_t *w, const bridge_config_t *cfg)
{
    const uint32_t i = find_story(nullptr);

    if (!w || i == WORLDS || cfg->range_count > LOADS
        || cfg->phase_count > LOADS || cfg->order_count > LOADS)
        return;
    stories[i].w = w;
    stories[i].cfg = inputs_copy_config(&stories[i].copies, cfg);
    stories[i].order = stories[i].cfg->order;
    stories[i].order_count = cfg->order_count;
}

/* The pairs of now: a new world gets them at once. */
void inputs_tell_order(const bridge_world_t *w, const bridge_order_t *pairs,
    uint32_t count)
{
    const uint32_t i = find_story(w);

    if (i == WORLDS)
        return;
    if (count > LOADS) {
        inputs_drop_story(w);
        return;
    }
    stories[i].order = inputs_copy_order(&stories[i].copies, pairs, count);
    stories[i].order_count = count;
}

/* A reload can change the version of an identity: the text after its @. */
static bool is_same_module(const char *a, const char *b)
{
    const size_t len = strcspn(a, "@");

    return (len == strcspn(b, "@") && !memcmp(a, b, len));
}

/*
** Takes the first load out of a full story that has 2 later loads of its module:
** inputs_find_load is asked for the last 2 only.
*/
static void forget_load(uint32_t i)
{
    const bridge_artifact_t **loads = stories[i].loads;
    uint32_t later = 0;
    uint32_t k = 0;

    for (; k < stories[i].count && later < 2; k += later < 2) {
        later = 0;
        for (uint32_t n = k + 1; n < stories[i].count; n++)
            later += is_same_module(loads[n]->cfg.identity,
                loads[k]->cfg.identity);
    }
    if (later < 2)
        return;
    stories[i].count--;
    memmove(loads + k, loads + k + 1, (stories[i].count - k)
        * sizeof(*loads));
}

/*
** A module that no copy holds ends the story of its world. A first load loses
** nothing, so it accepts no loss. A reload writes no setting into a component:
** docs/extern/bridge.h.md, *The settings*. So its new world writes none.
*/
void inputs_tell_story(const bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count, bool again)
{
    const uint32_t i = find_story(w);
    bridge_artifact_t one;

    for (uint32_t k = 0; i < WORLDS && k < count; k++) {
        if (stories[i].count == LOADS)
            forget_load(i);
        if (stories[i].count == LOADS || (a[k].bytes
            && a[k].len > KEPT_BYTES) || a[k].cfg.setting_count > LOADS
            || a[k].cfg.phase_count > LOADS) {
            inputs_drop_story(w);
            return;
        }
        one = a[k];
        one.cfg.loss_count = BRIDGE_NONE;
        one.cfg.config = again ? BRIDGE_NO_CONFIG : one.cfg.config;
        stories[i].loads[stories[i].count++] = inputs_copy_artifacts(
            &stories[i].copies, &one, 1);
    }
}

/* The config of a world that a new world can follow, with the pairs of now. */
bool inputs_read_config(const bridge_world_t *w, bridge_config_t *cfg)
{
    const uint32_t i = off ? WORLDS : find_story(w);

    if (i == WORLDS)
        return (false);
    *cfg = *stories[i].cfg;
    cfg->order = stories[i].order;
    cfg->order_count = stories[i].order_count;
    return (true);
}

/* A version of a module: the last one, or the one that is so far back. */
const bridge_artifact_t *inputs_find_load(const bridge_world_t *w,
    const char *identity, uint32_t back)
{
    const uint32_t i = find_story(w);
    uint32_t k = i < WORLDS ? stories[i].count : 0;

    while (k && (!is_same_module(stories[i].loads[k - 1]->cfg.identity,
        identity) || back--))
        k--;
    return (k ? stories[i].loads[k - 1] : nullptr);
}

/* A native module tells there that its new world shows it a wrong place. */
static void hear_peer(void *ud, const bridge_record_t *r)
{
    (void)ud;
    if (r->level == BRIDGE_ERR)
        (void)snprintf(said, sizeof(said), "%s", r->text);
    if (!strncmp(r->text, "strange memory", 14))
        inputs_break("reloads, and a new world shows a wrong place", 1, 0);
}

/* The description of type k in the list of a world, until the next call. */
static const bridge_description_t *describe(bridge_world_t *w, int k)
{
    alignas(8) static uint8_t room[DESCRIBED];
    const int64_t len = bridge_describe(w, nullptr, (uint32_t)k,
        (bridge_buffer_t){ room, sizeof(room) });

    if (len > 0 && len <= (int64_t)sizeof(room))
        return ((const void *)room);
    inputs_break("has a type with no description that its law can read, at",
        (uint64_t)k, (uint64_t)len);
    return (nullptr);
}

static const char *name_type(bridge_world_t *w, int k)
{
    static char name[128];
    const bridge_description_t *d = describe(w, k);

    (void)snprintf(name, sizeof(name), "%.*s", d ? (int)d->declaration.name_len
        : 0, d ? (const char *)d + d->declaration.name : "");
    return (name);
}

/* A field of a type of the world, or an item of its lists, is of the type. */
static bool is_named(bridge_world_t *w, const char *name)
{
    const int n = bridge_count_types(w);
    const size_t len = strlen(name);

    for (int k = 0; k < n; k++) {
        const bridge_description_t *d = describe(w, k);
        const char *room = (const char *)d;
        const bridge_field_t *f = d ? (const void *)(room + d->fields)
            : nullptr;

        for (uint32_t i = 0; d && i < d->field_count; i++)
            if (f[i].type_len == len && !memcmp(room + f[i].type, name, len))
                return (true);
    }
    return (false);
}

/*
** A line f of a plan finds a type, a line g finds the types of a stem, and a line t
** declares a type, after 4 numbers.
*/
static bool names(const char *line, const char *name)
{
    const size_t len = strlen(name);
    const bool states = line[0] == 't';
    char stem[24];
    unsigned count;

    for (uint32_t i = 0; states && i < 4 && line[1]; i++)
        line += strcspn(line + 2, " ") + 1;
    if ((states || line[0] == 'f') && !strncmp(line + 2, name, len))
        return (!line[2 + len] || line[2 + len] == ' ');
    return (sscanf(line, "g %u %23s", &count, stem) == 2 && !strncmp(name,
        stem, strlen(stem)) && (unsigned)atoi(name + strlen(stem)) < count);
}

/* Whether a line of this letter names the type. The letter 0 is each that finds. */
static bool plan_finds(const bridge_artifact_t *a, const char *name,
    char letter)
{
    for (uint32_t k = 0; a && k < a->cfg.setting_count; k++) {
        const bridge_setting_t *s = &a->cfg.settings[k];

        for (uint32_t x = 0; s->kind == BRIDGE_LIST && s->v.l->item
            == BRIDGE_STRING && x < s->v.l->count; x++)
            if ((letter ? s->v.l->items[x].s[0] == letter
                : s->v.l->items[x].s[0] != 't') && names(s->v.l->items[x].s, name))
                return (true);
    }
    return (false);
}

static bool has_type(bridge_world_t *w, const char *name)
{
    const int n = bridge_count_types(w);

    for (int k = 0; k < n; k++)
        if (!strcmp(name_type(w, k), name))
            return (true);
    return (false);
}

/* Whether the module of a type comes after place m of the list of modules. */
static bool is_after(const bridge_module_info_t *is, int n, int m,
    const char *name)
{
    const size_t len = strcspn(name, ":") + 1;

    for (int i = m + 1; i < n && i < INPUTS_MODULES; i++)
        if (!strncmp(name, is[i].identity, len))
            return (true);
    return (false);
}

/*
** Whether a module found a type in a phase then, and its instance of now finds or
** declares that type as it starts. A system of the module found it, or the type is of a module
** that comes after it in the list, so `init` can have been too early.
*/
bool inputs_finds_late(bridge_world_t *w, const void *const *then)
{
    static bridge_module_info_t is[INPUTS_MODULES];
    const int n = bridge_list_modules(w, is, INPUTS_MODULES);
    const int types = bridge_count_types(w);
    const bridge_artifact_t *now;
    char name[256];

    for (int k = 0; k < types; k++) {
        (void)snprintf(name, sizeof(name), "%s", name_type(w, k));
        for (int m = 0; m < n && m < INPUTS_MODULES; m++) {
            now = inputs_find_load(w, is[m].identity, 0);
            if (now != then[m] && (plan_finds(now, name, 'f')
                || plan_finds(now, name, 't'))
                && (plan_finds(then[m], name, 'g')
                || (plan_finds(then[m], name, 'f') && is_after(is, n, m,
                name))))
                return (true);
        }
    }
    return (false);
}

/*
** A module can have a field of a type that a later module of the list declares
** now, or none. It can also find such a type, and its system then names a slot
** that it does not have. A new world cannot load it at that place, and
** the text of the refusal says which one of these it is.
*/
static bool is_early(bridge_world_t *w, bridge_world_t *peer,
    const bridge_artifact_t *a)
{
    const int types = bridge_count_types(w);
    char name[256];

    if (plan_read_missing(said, name, sizeof(name)))
        return (has_type(w, name) && !has_type(peer, name));
    for (int k = 0; strstr(said, ", which it never declared") && k < types;
        k++) {
        (void)snprintf(name, sizeof(name), "%s", name_type(w, k));
        if (!has_type(peer, name) && plan_finds(a, name, 0))
            return (true);
    }
    return (false);
}

/*
** Loads the last version of each module, in the order of the world. A module
** that stopped has no system in its world, and a new world cannot do that: then
** no module loads. PEER_SAME says that each one is there.
*/
static enum peer_end load_last(bridge_world_t *w, bridge_world_t *peer, int n)
{
    const bridge_artifact_t *a;

    if (n < 0 || n > INPUTS_MODULES) {
        inputs_break("reloads, and has more modules than its law reads",
            (uint64_t)n, (uint64_t)INPUTS_MODULES);
        return (PEER_STOPPED);
    }
    for (int m = 0; m < n; m++)
        if (list[m].state != BRIDGE_RUNNING)
            return (PEER_STOPPED);
    for (int m = 0; m < n; m++) {
        a = inputs_find_load(w, list[m].identity, 0);
        said[0] = '\0';
        if (a && !bridge_load(peer, a))
            continue;
        if (!a || !is_early(w, peer, a)) {
            printf("a new world says: %s\n", said);
            inputs_break("reloads, and a new world refuses its module",
                (uint64_t)m, (uint64_t)n);
        }
        return (PEER_EARLY);
    }
    return (PEER_SAME);
}

/*
** Whether a new world has the same types. One that it has not is held by a
** finder, or by a field of another type: else nothing holds it, and it stays
** after its last module.
*/
static bool judge_types(bridge_world_t *w, bridge_world_t *peer, int n)
{
    const int types = bridge_count_types(w);
    int more = 0;
    char name[128];
    bool held;

    for (int k = 0; k < types; k++) {
        (void)snprintf(name, sizeof(name), "%s", name_type(w, k));
        if (has_type(peer, name))
            continue;
        more++;
        held = is_named(w, name);
        for (int m = 0; m < n && !held; m++)
            held = plan_finds(inputs_find_load(w, list[m].identity, 0), name,
                0);
        if (held)
            continue;
        printf("nothing holds the type '%s'\n", name);
        inputs_break("keeps a type that nothing holds, at", (uint64_t)k, 0);
    }
    if (bridge_count_types(peer) + more != types)
        inputs_break("has other types than its modules declare",
            (uint64_t)types, (uint64_t)(bridge_count_types(peer) + more));
    return (!more);
}

static void judge_peer(bridge_world_t *w, bridge_world_t *peer,
    const uint8_t *image, int64_t len)
{
    bridge_budget_t used[2] = {};
    int64_t got_len = 0;
    uint8_t *got = nullptr;

    if (bridge_apply_image(peer, image, (uint64_t)len))
        inputs_break("gives an image that a new world refuses", 1, 0);
    else
        got = inputs_take_due(peer, &got_len);
    if (got && (got_len != len || memcmp(got, image, (size_t)len)))
        inputs_break("gives an image that a new world gives otherwise",
            (uint64_t)got_len, (uint64_t)len);
    free(got);
    (void)bridge_usage(w, &used[0], nullptr);
    (void)bridge_usage(peer, &used[1], nullptr);
    if (memcmp(&used[0], &used[1], sizeof(used[0])))
        inputs_break("uses another budget than a new world", 1, 0);
}

/*
** A native module has 1 memory for all worlds. A part whose modules tell what
** they kept there says so here, for the rest of the seed.
*/
void inputs_meet(bool meets)
{
    off = !meets;
}

bool inputs_meets(void)
{
    return (!off);
}

static enum peer_end meet(bridge_world_t *w, bridge_world_t *peer,
    const uint8_t *image, int64_t len)
{
    const int n = bridge_list_modules(w, list, INPUTS_MODULES);
    const enum peer_end end = load_last(w, peer, n);

    if (end != PEER_SAME)
        return (end);
    if (!judge_types(w, peer, n))
        return (PEER_MORE);
    judge_peer(w, peer, image, len);
    said[0] = '\0';
    inputs_judge_since(w, peer, image, len, said);
    if (said[0])
        printf("a new world says: %s\n", said);
    inputs_judge_empty(peer);
    return (PEER_SAME);
}

/*
** After a reload, taken or refused, a new world loads only the last version of
** each module. It takes the image of the world, gives the same bytes, and uses as
** much of each key of the budget: nothing of the older versions stays. It also
** takes an image from before the reloads and the delta since. Then it unloads each
** module, and uses no byte of the arena, the columns or the heap. A world can
** have a type that only a finder holds, or that only a field of another type
** names. No new world has that type, so it takes no image of such a one. The
** world can be one that had a way with orphans.
*/
void inputs_meet_peer(bridge_world_t *w, enum inputs_met met)
{
    bridge_config_t cfg;
    const bool told = inputs_read_config(w, &cfg);
    int64_t len = 0;
    uint8_t *image = told ? inputs_take_due(w, &len) : nullptr;
    bridge_world_t *peer;

    if (!off && !told && met != INPUTS_KEPT)
        inputs_break("reloads, and no story of it is there", 1, 0);
    peer = image ? bridge_create(&cfg, hear_peer, nullptr) : nullptr;
    if (image && (!peer || bridge_seed_image(peer, image, (uint64_t)len)))
        inputs_break("reloads, and a new world refuses its seed", 1, 0);
    else if (peer)
        ends[met][meet(w, peer, image, len)]++;
    if (peer)
        (void)bridge_destroy(peer);
    free(image);
}
