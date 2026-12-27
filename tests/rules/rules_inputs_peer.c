/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#define INPUTS_OWN
#include "rules.h"
#include "rules_inputs_copy.h"

constexpr uint32_t WORLDS = 16;
constexpr uint32_t LOADS = 64;
constexpr int MODULES = 64;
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

static uint32_t met;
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
** nothing, so it accepts no loss.
*/
void inputs_tell_story(const bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count)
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
        stories[i].loads[stories[i].count++] = inputs_copy_artifacts(
            &stories[i].copies, &one, 1);
    }
}

static void hear_nothing(void *ud, const bridge_record_t *r)
{
    (void)ud;
    (void)r;
}

/*
** Loads the last version of each module, in the order of the world. A module
** that stopped has no system in its world, and a new world cannot do that.
*/
static bool load_last(bridge_world_t *w, bridge_world_t *peer, uint32_t i)
{
    static bridge_module_info_t list[MODULES];
    const int n = bridge_list_modules(w, list, MODULES);
    bool ok = n >= 0 && n <= MODULES;

    for (int m = 0; ok && m < n; m++) {
        uint32_t k = stories[i].count;

        while (k && strcmp(stories[i].loads[k - 1]->cfg.identity,
            list[m].identity))
            k--;
        ok = k && list[m].state == BRIDGE_RUNNING
            && !bridge_load(peer, stories[i].loads[k - 1]);
    }
    return (ok);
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
    bridge_config_t cfg = image ? *stories[i].cfg : (bridge_config_t){};
    bridge_world_t *peer;

    cfg.order = image ? stories[i].order : nullptr;
    cfg.order_count = image ? stories[i].order_count : 0;
    peer = image ? bridge_create(&cfg, hear_nothing, nullptr) : nullptr;
    if (peer && !bridge_seed_image(peer, image, (uint64_t)len)
        && load_last(w, peer, i)
        && bridge_count_types(peer) == bridge_count_types(w)) {
        judge_peer(w, peer, image, len);
        met++;
    }
    if (peer)
        (void)bridge_destroy(peer);
    free(image);
    if (!off)
        rules_need("a reload after which a new world takes the image", met);
}
