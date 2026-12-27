/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_load.h"

/*
** The rule of the on_unload policy of a type that its last declarer takes
** away. The keeper spawns 15 entities of game:Private, 10 of them with
** game:Position, and its shutdown destroys 1 of the 10. The counter reads
** game:Position and checks the 5 others. BRIDGE_DELETE deletes each carrier,
** BRIDGE_STRIP takes the type and keeps each entity, and BRIDGE_SWEEP takes
** the type and deletes each entity that it leaves with nothing. The unload
** frees each empty table, for each table_keep.
**
** The rule of a held type: a type stays while a module declares it or a
** module's type holds it in a field. While it stays, a declaration of
** another layout is refused; once nobody holds it, that declaration loads.
*/

static const char KEEPER[] = "game:keeper@0.1.0";
static const char COUNTER[] = "view:counter@0.1.0";
static const char *const ROSTER[2] = { "game:Position", "game:Roster" };

typedef struct {
    const char *file;
    uint32_t rows;
    uint32_t alive;
    uint64_t entities;
} ral_policy_t;

static const ral_policy_t POLICIES[3] = { { "keeper-delete", 0, 0, 1 },
    { "keeper-strip", 9, 5, 15 }, { "keeper-sweep", 9, 0, 10 } };

static const char *const KINDS[3] = { "BRIDGE_DELETE", "BRIDGE_STRIP",
    "BRIDGE_SWEEP" };

static bool load_pair(host_t *h, const ral_policy_t *p, bool counter_first,
    rules_try_t *t)
{
    bridge_artifact_t a[2];
    int first = counter_first ? 1 : 0;

    ral_state(&a[0], KEEPER, p->file);
    a[0].cfg.spawns = 32;
    ral_state(&a[1], COUNTER, "counter");
    a[1].cfg.read = ROSTER;
    a[1].cfg.read_count = 2;
    if (bridge_load(h->w, &a[first]) || bridge_load(h->w, &a[1 - first]))
        return (kept_fail(t, "a load was refused: %s", ral_last_error()));
    return (true);
}

static bool keeps_empty(bridge_world_t *w)
{
    bridge_table_row_t tables[64] = {};
    int count = bridge_list_tables(w, tables, 64);
    bool kept = false;

    for (int i = 0; i < count && i < 64; i++)
        kept = kept || tables[i].kept;
    return (kept);
}

static bool drop_keeper(host_t *h, const ral_policy_t *p, rules_rng_t *r,
    rules_try_t *t)
{
    uint32_t arg[2] = {};
    uint32_t frames = 1 + rules_below(r, 3);
    bridge_budget_t used;

    for (uint32_t k = 0; k < frames; k++)
        if (ral_frame(h->w))
            return (kept_fail(t, "a frame before the unload was refused"));
    if (!ral_logs(COUNTER, "left", UINT32_MAX, arg) || arg[0] != 10
        || arg[1] != 5)
        return (kept_fail(t, "before the unload, the counter saw %u %u",
            arg[0], arg[1]));
    if (bridge_unload(h->w, KEEPER))
        return (kept_fail(t, "the unload was refused: %s", ral_last_error()));
    if (keeps_empty(h->w))
        return (kept_fail(t, "%s left an empty table", p->file));
    for (uint32_t k = 0; k < frames; k++)
        if (ral_frame(h->w))
            return (kept_fail(t, "a frame after the unload was refused"));
    (void)ral_logs(COUNTER, "left", UINT32_MAX, arg);
    if (arg[0] != p->rows || arg[1] != p->alive)
        return (kept_fail(t, "%s left %u rows and %u alive, and the rule says "
            "%u and %u", p->file, arg[0], arg[1], p->rows, p->alive));
    (void)bridge_usage(h->w, &used, nullptr);
    if (used.entities != p->entities)
        return (kept_fail(t, "%s left %llu entities, and the rule says %llu",
            p->file, (unsigned long long)used.entities,
            (unsigned long long)p->entities));
    return (true);
}

bool rules_unload_policy(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0x9011ull };
    uint32_t seen[3] = {};
    host_t h;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 6; i++) {
        const ral_policy_t *p = &POLICIES[i % 3];
        bool counter_first = rules_below(&r, 2);

        ral_init(&h);
        h.cfg.table_keep = 1 + rules_below(&r, 4);
        ok = ral_create(&h, t) && load_pair(&h, p, counter_first, t)
            && drop_keeper(&h, p, &r, t);
        ral_close(&h);
        seen[i % 3] += ok;
        if (!ok)
            printf("unload-policy: seed %llu: trial %u: %s, counter first "
                "%d\n", (unsigned long long)t->seed, i, p->file,
                counter_first);
    }
    if (ok)
        ral_reach("unload-policy", t, KINDS, seen, 3);
    return (ok && !t->why[0]);
}

enum { RAL_TYPER, RAL_USER, RAL_RETYPE, RAL_HELD };

static const char *const HELD_IDS[3] = { "game:typer@0.1.0",
    "game:user@0.1.0", "game:retype@0.1.0" };
static const char *const HELD_FILES[3] = { "typer", "user", "retype-vec2" };
static const char *const HELD_KINDS[4] = { "loads of the typer",
    "loads of the user", "loads of another layout",
    "refusals of a held type" };

typedef struct {
    host_t h;
    bool loaded[3];
    uint32_t seen[4];
} ral_held_t;

/* Whether the load of module k loads, or -1 where the rule makes no claim. */
static int judge_load(const ral_held_t *s, uint32_t k)
{
    bool held = s->loaded[RAL_TYPER] || s->loaded[RAL_USER];

    if (s->loaded[k])
        return (-1);
    if (k == RAL_TYPER)
        return (s->loaded[RAL_RETYPE] ? -1 : 1);
    if (k == RAL_USER)
        return (s->loaded[RAL_TYPER] ? 1 : -1);
    return (held ? 0 : 1);
}

static bool act(ral_held_t *s, rules_rng_t *r, rules_try_t *t)
{
    uint32_t k = rules_below(r, 3);
    int want = judge_load(s, k);
    bridge_artifact_t a;
    int rc;

    if (s->loaded[k] && rules_below(r, 3)) {
        s->loaded[k] = false;
        if (bridge_unload(s->h.w, HELD_IDS[k]))
            return (kept_fail(t, "the unload of '%s' was refused",
                HELD_IDS[k]));
        return (ral_frame(s->h.w) == 0 || kept_fail(t, "a frame was refused"));
    }
    if (want < 0)
        return (true);
    ral_state(&a, HELD_IDS[k], HELD_FILES[k]);
    a.cfg.spawns = 8;
    rc = bridge_load(s->h.w, &a);
    if ((rc == 0) != (want == 1))
        return (kept_fail(t, "the load of '%s' gave %d, and the rule says %d: "
            "%s", HELD_IDS[k], rc, want, ral_last_error()));
    s->loaded[k] = want == 1;
    s->seen[want == 1 ? k : RAL_HELD]++;
    return (true);
}

bool rules_unload_held(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0x4e1dull };
    static ral_held_t s;
    uint32_t seen[4] = {};
    bool ok = true;

    for (uint32_t i = 0; ok && i < 4; i++) {
        s = (ral_held_t){};
        ral_init(&s.h);
        ok = ral_create(&s.h, t);
        for (uint32_t n = 0; ok && n < 24; n++)
            ok = act(&s, &r, t);
        ral_close(&s.h);
        for (uint32_t k = 0; k < 4; k++)
            seen[k] += s.seen[k];
    }
    if (ok)
        ral_reach("unload-held", t, HELD_KINDS, seen, 4);
    return (ok && !t->why[0]);
}
