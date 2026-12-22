/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules.h"

static const char ME[] = "shown:shown@0.1.0";
static const char QUEUED[] = "queued:queued@0.1.0";
static const char *const SEEN[1] = { "seen:Seen" };

static const char *const NAMES[RULES_TYPES] = { "shown:Pos", "shown:Mark",
    "shown:Lit", "shown:Near", "shown:Cell", "shown:World", "shown:Label",
    "shown:Zone" };

static uint32_t find_type(bridge_world_t *w, const char *name)
{
    alignas(8) uint8_t room[512];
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

static void set_host(host_t *h)
{
    host_init(h, 0, nullptr);
    h->cfg.backend_count = 1;
    h->cfg.budget.entities = 2 * RULES_ROOM;
    h->cfg.budget.columns = 1 << 27;
    h->cfg.budget.sparse_sets = 2;
    h->cfg.budget.direct_indexed = 1;
    h->cfg.budget.heap = 1 << 16;
    h->cfg.track_changes = BRIDGE_TRUE;
    h->cfg.table_keep = 4;
    h->sink = rules_hear;
}

static int load(rules_world_t *s)
{
    bridge_artifact_t a;

    host_state_guarded(&a, ME, "shown");
    a.cfg.spawns = (s->base < RULES_SMALL ? RULES_SMALL : s->base) + 512;
    a.cfg.persistent = 256;
    a.cfg.changes = 4096;
    if (bridge_load(s->h.w, &a))
        return (1);
    host_state_guarded(&a, QUEUED, "queued");
    a.cfg.spawns = 256;
    a.cfg.read = SEEN;
    a.cfg.read_count = 1;
    if (bridge_load(s->h.w, &a))
        return (1);
    for (uint32_t i = 0; i < RULES_TYPES; i++)
        s->types[i] = find_type(s->h.w, NAMES[i]);
    return (0);
}

/*
** The test modules keep C statics, and one process loads each module once,
** so all live worlds share them. The world opened last holds them: only it
** may run frames.
*/
static const rules_world_t *holder;

void rules_frame(rules_world_t *s)
{
    if (s != holder)
        s->foreign++;
    host_run_frames_unsaid(s->h.w, 1);
}

int rules_open(rules_world_t *s, uint64_t seed, uint32_t count)
{
    rules_rng_t r = { seed ^ 0x51ed270b27f4a1c3ull };
    rules_bytes_t image;

    *s = (rules_world_t){ .base = count };
    set_host(&s->h);
    s->h.w = bridge_create(&s->h.cfg, s->h.sink, nullptr);
    if (!s->h.w || load(s))
        return (1);
    holder = s;
    for (uint32_t i = 0; i < count; i++)
        rules_spawn(s, &r);
    rules_frame(s);
    s->since = (uint32_t)bridge_read_tick(s->h.w);
    image = rules_take(s->h.w, -1);
    free(image.at);
    return (image.len > 0 ? 0 : 1);
}

void rules_close(rules_world_t *s, rules_try_t *t)
{
    t->changes += s->changes;
    t->lists_refused += s->lists_refused;
    t->odd += s->odd;
    t->skipped += s->refused;
    t->foreign += s->foreign;
    t->lists += s->lists;
    (void)bridge_destroy(s->h.w);
    s->h.w = nullptr;
    if (holder == s)
        holder = nullptr;
}
