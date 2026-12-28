/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "rules_plan.h"

static const char ME[] = "shown:shown@0.1.0";
static const char QUEUED[] = "queued:queued@0.1.0";
static const char *const SEEN[1] = { "seen:Seen" };

static const char *const NAMES[RULES_TYPES] = { "shown:Pos", "shown:Mark",
    "shown:Lit", "shown:Near", "shown:Cell", "shown:World", "shown:Label",
    "shown:Zone" };

static void set_host(host_t *h)
{
    host_init(h);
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

/* Finds the types again: a load and an unload move their places. */
void rules_find_types(rules_world_t *s)
{
    for (uint32_t i = 0; i < RULES_TYPES; i++)
        s->types[i] = plan_find_type(s->h.w, NAMES[i]);
}

/* Loads the 2 modules of the generator. */
int rules_load_shown(rules_world_t *s)
{
    bridge_artifact_t a;

    host_state_guarded(&a, ME, "shown");
    a.cfg.spawns = (s->base < RULES_SMALL ? RULES_SMALL : s->base) + 128;
    a.cfg.persistent = 256;
    a.cfg.spans = 1 << 16;
    a.cfg.changes = 4096;
    a.cfg.max_system_failures = BRIDGE_NO_LIMIT;
    if (bridge_load(s->h.w, &a))
        return (1);
    host_state_guarded(&a, QUEUED, "queued");
    a.cfg.spawns = 256;
    a.cfg.read = SEEN;
    a.cfg.read_count = 1;
    if (bridge_load(s->h.w, &a))
        return (1);
    rules_find_types(s);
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

/* Opens the world of a seed, after set changed what its host states. */
int rules_open_with(rules_world_t *s, uint64_t seed, uint32_t count,
    void (*set)(host_t *h))
{
    rules_rng_t r = { seed ^ 0x51ed270b27f4a1c3ull };
    rules_bytes_t image;

    *s = (rules_world_t){ .base = count };
    set_host(&s->h);
    if (set)
        set(&s->h);
    s->h.w = bridge_create(&s->h.cfg, s->h.sink, nullptr);
    if (!s->h.w || rules_load_shown(s))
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

int rules_open(rules_world_t *s, uint64_t seed, uint32_t count)
{
    return (rules_open_with(s, seed, count, nullptr));
}

/* The writes of the generator are refused for a dead entity only. */
bool rules_took_all(rules_try_t *t, bool ok, bool lists)
{
    if (!ok || (!t->odd && !t->foreign && !(lists && t->lists_refused)))
        return (ok);
    snprintf(t->why, sizeof(t->why), "%llu writes and %llu lists refused for "
        "a reason other than a dead entity, and %llu frames on a world that "
        "does not hold the module statics", (unsigned long long)t->odd,
        (unsigned long long)t->lists_refused, (unsigned long long)t->foreign);
    return (false);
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
