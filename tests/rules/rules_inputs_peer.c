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
#include "rules.h"
#include "rules_inputs_copy.h"

constexpr uint32_t WORLDS = 16;
constexpr uint32_t LOADS = 64;
constexpr uint64_t KEPT_BYTES = 1 << 16;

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
static uint32_t met;
static char said[512];
static bool off;

/* Each part counts its own new worlds. */
void inputs_open_peers(void)
{
    met = 0;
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

/* The config of a world that a new world can follow, or null. */
const bridge_config_t *inputs_find_config(const bridge_world_t *w)
{
    const uint32_t i = off ? WORLDS : find_story(w);

    return (i < WORLDS ? stories[i].cfg : nullptr);
}

/* A version of a module: the last one, or the one that is so far back. */
const bridge_artifact_t *inputs_find_load(const bridge_world_t *w,
    const char *identity, uint32_t back)
{
    const uint32_t i = find_story(w);
    uint32_t k = i < WORLDS ? stories[i].count : 0;

    while (k && (strcmp(stories[i].loads[k - 1]->cfg.identity, identity)
        || back--))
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

/* The name of type k in the list of a world. */
static const char *name_type(bridge_world_t *w, int k)
{
    alignas(8) static uint8_t room[1 << 14];
    static char name[128];
    const bridge_description_t *d = (const void *)room;

    if (bridge_describe(w, nullptr, (uint32_t)k, (bridge_buffer_t){ room,
        sizeof(room) }) <= 0)
        inputs_break("does not describe its type", (uint64_t)k, 0);
    else
        (void)snprintf(name, sizeof(name), "%.*s",
            (int)d->declaration.name_len, (const char *)room
            + d->declaration.name);
    return (name);
}

/* A field of a type of the world, or an item of its lists, is of the type. */
static bool is_named(bridge_world_t *w, const char *name)
{
    alignas(8) static uint8_t room[1 << 14];
    const bridge_description_t *d = (const void *)room;
    const int n = bridge_count_types(w);
    const size_t len = strlen(name);

    for (int k = 0; k < n; k++) {
        const bool has = bridge_describe(w, nullptr, (uint32_t)k,
            (bridge_buffer_t){ room, sizeof(room) }) > 0;
        const bridge_field_t *f = (const void *)(room + d->fields);

        for (uint32_t i = 0; has && i < d->field_count; i++)
            if (f[i].type_len == len && !memcmp(room + f[i].type, name, len))
                return (true);
    }
    return (false);
}

/* The name of a type is in a text of its own namespace with no prefix. */
static bool has_word(const char *text, const char *word)
{
    const size_t len = strlen(word);

    for (const char *at = text; (at = strstr(at, word)); at += len)
        if (at > text && at[-1] == ' ' && !strchr("abcdefghijklmnopqrstuvwxyz"
            "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_", at[len]))
            return (true);
    return (false);
}

/*
** A line f of a plan finds a type, and a line g the types of a stem. A line t
** can have a field of a type: then the plan names it.
*/
static bool finds(const char *line, const char *name, bool fields)
{
    const char *body = strchr(line, '{');
    const char *own = strchr(name, ':');
    const size_t len = strlen(name);
    char stem[24];
    unsigned count;

    if (line[0] == 'f' && !strncmp(line + 2, name, len))
        return (!line[2 + len] || line[2 + len] == ' ');
    if (fields && line[0] == 't' && body)
        return (has_word(body, name) || (own && has_word(body, own + 1)));
    return (sscanf(line, "g %u %23s", &count, stem) == 2 && !strncmp(name,
        stem, strlen(stem)) && (unsigned)atoi(name + strlen(stem)) < count);
}

static bool plan_finds(const bridge_artifact_t *a, const char *name,
    bool fields)
{
    for (uint32_t k = 0; a && k < a->cfg.setting_count; k++) {
        const bridge_setting_t *s = &a->cfg.settings[k];

        for (uint32_t x = 0; s->kind == BRIDGE_LIST && s->v.l->item
            == BRIDGE_STRING && x < s->v.l->count; x++)
            if (finds(s->v.l->items[x].s, name, fields))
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

/*
** A module can find a type, or have a field of one, that a later module of the
** list declares now, or none. A new world cannot load it at that place.
*/
static bool is_early(bridge_world_t *w, bridge_world_t *peer,
    const bridge_artifact_t *a)
{
    const int types = bridge_count_types(w);
    char name[128];

    for (int k = 0; k < types; k++) {
        (void)snprintf(name, sizeof(name), "%s", name_type(w, k));
        if (!has_type(peer, name) && plan_finds(a, name, true))
            return (true);
    }
    return (false);
}

/*
** Loads the last version of each module, in the order of the world. A module
** that stopped has no system in its world, and a new world cannot do that: then
** no module loads, and the answer is no.
*/
static bool load_last(bridge_world_t *w, bridge_world_t *peer, int n)
{
    const bridge_artifact_t *a;

    if (n < 0 || n > INPUTS_MODULES) {
        inputs_break("reloads, and has more modules than its law reads",
            (uint64_t)n, (uint64_t)INPUTS_MODULES);
        return (false);
    }
    for (int m = 0; m < n; m++)
        if (list[m].state != BRIDGE_RUNNING)
            return (false);
    for (int m = 0; m < n; m++) {
        a = inputs_find_load(w, list[m].identity, 0);
        if (a && !bridge_load(peer, a))
            continue;
        if (!a || !is_early(w, peer, a)) {
            printf("a new world says: %s\n", said);
            inputs_break("reloads, and a new world refuses its module",
                (uint64_t)m, (uint64_t)n);
        }
        return (false);
    }
    return (true);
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
            held = plan_finds(inputs_find_load(w, list[m].identity, 0), name, false);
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
        got = inputs_take(peer, &got_len);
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

/*
** After a reload, a new world loads only the last version of each module. It
** takes the image of the world, gives the same bytes, and uses as much of each
** key of the budget: nothing of the older versions stays. A world can have a
** type that only a finder holds, or that only a field of another type names. No
** new world has that type, so it takes no image of such a one.
*/
void inputs_meet_peer(bridge_world_t *w)
{
    const uint32_t i = off ? WORLDS : find_story(w);
    int64_t len = 0;
    uint8_t *image = i < WORLDS ? inputs_take(w, &len) : nullptr;
    const int n = bridge_list_modules(w, list, INPUTS_MODULES);
    bridge_config_t cfg = image ? *stories[i].cfg : (bridge_config_t){};
    bridge_world_t *peer;

    if (!off && i == WORLDS)
        inputs_break("reloads, and no story of it is there", 1, 0);
    cfg.order = image ? stories[i].order : nullptr;
    cfg.order_count = image ? stories[i].order_count : 0;
    peer = image ? bridge_create(&cfg, hear_peer, nullptr) : nullptr;
    if (image && (!peer || bridge_seed_image(peer, image, (uint64_t)len)))
        inputs_break("reloads, and a new world refuses its seed", 1, 0);
    else if (peer && load_last(w, peer, n) && judge_types(w, peer, n)) {
        judge_peer(w, peer, image, len);
        met++;
    }
    if (peer)
        (void)bridge_destroy(peer);
    free(image);
    if (!off)
        rules_need("a reload after which a new world takes the image", met);
}
