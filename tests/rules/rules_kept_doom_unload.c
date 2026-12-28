/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept_doom.h"

/*
** A module of the holders, and one of a type pa:X that some entities have. The
** second module goes, or its reload leaves the type out. Then the entities die
** that its on_unload tells, or that were husks of the type. After them die the
** ids that Bridge held ready for that module. Each step is a barrier for the
** holders: docs/extern/bridge_abi.h.md, *Removed values*.
*/
constexpr uint32_t GONE_ENTITIES = 12;
constexpr uint32_t GONE_READY = 3;
constexpr uint32_t GONE_NAMES = GONE_ENTITIES + GONE_READY;
constexpr uint32_t GONE_X = 2;

static const char LEAVES[] = "pb:two@0.1.0";
static const char *const NAMES[3] = { "pa:T0", "pa:T1", "pb:X" };

/*
** A name is a place plus 1, and 0 is none. The field 0 of a value clears and
** the field 1 cascades.
*/
typedef struct {
    plan_world_t w;
    uint64_t ids[GONE_NAMES];
    uint32_t types[3];
    enum bridge_on_unload policy;
    bool keeps;
    bool reloads;
    bool has[GONE_NAMES][3];
    bool dead[GONE_NAMES];
    bool husk[GONE_NAMES];
    uint32_t names[GONE_NAMES][2][2];
    uint32_t doomed;
} gone_t;

static bool load_both(gone_t *s, rules_rng_t *r)
{
    static const enum bridge_storage KEPTS[3] = { BRIDGE_TABLE,
        BRIDGE_SPARSE_SET, BRIDGE_DIRECT_INDEXED };
    const plan_module_t holds = { .identity = doom_module, .file = "planned",
        .spawns = GONE_ENTITIES };
    const plan_module_t leaves = { .identity = LEAVES, .file = "planned-two",
        .spawns = GONE_READY };
    plan_t p = {};
    plan_t q = {};

    for (uint32_t k = 0; k < GONE_X; k++)
        plan_add(&p, "t 1 %u 16 8 %s { bridge_ref_clear_t a; "
            "bridge_ref_cascade_t b; }", KEPTS[rules_below(r, 3)], NAMES[k]);
    for (uint32_t k = 0; k < GONE_X; k++)
        plan_add(&p, "o %u %u.1.1 - - -", (uint32_t)BRIDGE_ON_LEAVE, k);
    plan_add(&q, "p %u", (uint32_t)s->policy);
    plan_add(&q, "t %u %u 4 4 %s { uint32_t v; }", 1 + 8 * s->keeps,
        KEPTS[rules_below(r, 3)], NAMES[GONE_X]);
    s->w.wide = true;
    return (!plan_open(&s->w) && !plan_load(&s->w, &p, &holds)
        && !plan_load(&s->w, &q, &leaves));
}

/*
** The second module keeps 3 ids ready. The host takes the first of them. A write
** of no edit is a barrier, which gives each module its new ids. So the new third
** one is the last id of the world, which has no free one.
*/
static bool spawn(gone_t *s)
{
    bridge_budget_t used = {};
    uint64_t first;

    if (bridge_spawn(s->w.h.w, doom_module, s->ids, GONE_ENTITIES)
        || bridge_write(s->w.h.w, doom_module, nullptr, 0)
        || bridge_spawn(s->w.h.w, LEAVES, &first, 1)
        || bridge_write(s->w.h.w, LEAVES, nullptr, 0))
        return (false);
    for (uint32_t i = 0; i < GONE_READY; i++)
        s->ids[GONE_ENTITIES + i] = first + 1 + i;
    (void)bridge_usage(s->w.h.w, &used, nullptr);
    s->ids[GONE_NAMES - 1] = 1ull << 32 | (uint32_t)used.entities;
    for (uint32_t k = 0; k < 3; k++)
        s->types[k] = plan_find_type(s->w.h.w, NAMES[k]);
    return (true);
}

/* No name, one of a few entities, a ready id, or any of them. */
static uint32_t pick_name(rules_rng_t *r)
{
    const uint32_t kind = rules_below(r, 6);

    if (kind < 2)
        return (rules_below(r, 4));
    return (kind < 4 ? GONE_NAMES - rules_below(r, GONE_READY)
        : 1 + rules_below(r, GONE_NAMES));
}

static bool fill(gone_t *s, rules_rng_t *r)
{
    static const uint32_t value = 7;
    uint64_t v[GONE_ENTITIES][2][2];
    bridge_edit_t mine[2 * GONE_ENTITIES];
    bridge_edit_t other[GONE_ENTITIES];
    uint32_t n = 0;
    uint32_t m = 0;

    for (uint32_t e = 0; e < GONE_ENTITIES; e++) {
        for (uint32_t k = 0; k < 2; k++) {
            s->has[e][k] = rules_below(r, 2);
            if (!s->has[e][k])
                continue;
            for (uint32_t f = 0; f < 2; f++) {
                const uint32_t name = f && !rules_below(r, 3)
                    ? s->names[e][k][0] : pick_name(r);

                s->names[e][k][f] = name;
                v[e][k][f] = name ? s->ids[name - 1] : 0;
            }
            mine[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[k],
                s->ids[e], v[e][k] };
        }
        s->has[e][GONE_X] = !rules_below(r, 3);
        if (s->has[e][GONE_X])
            other[m++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                s->types[GONE_X], s->ids[e], &value };
    }
    return ((!m || !bridge_write(s->w.h.w, LEAVES, other, m))
        && (!n || !bridge_write(s->w.h.w, doom_module, mine, n)));
}

static void end(gone_t *s, uint32_t e, bool husks)
{
    s->husk[e] |= husks && s->has[e][GONE_X];
    s->dead[e] = !s->husk[e] || !husks;
    for (uint32_t k = 0; k < 2; k++)
        s->has[e][k] = false;
}

/*
** The cascades of a step, which began with these entities dead. Each value that
** goes keeps its names, and then each field 0 that names a dead one is 0.
*/
static void settle(gone_t *s, bool husks)
{
    bool more = true;

    while (more) {
        more = false;
        for (uint32_t i = 0; i < 2 * GONE_ENTITIES; i++) {
            const uint32_t e = i / 2;
            const uint32_t to = s->has[e][i % 2] ? s->names[e][i % 2][1] : 0;

            if (!to || !s->dead[to - 1])
                continue;
            end(s, e, husks);
            s->doomed++;
            more = true;
        }
    }
    for (uint32_t i = 0; i < 2 * GONE_ENTITIES; i++) {
        uint32_t *name = s->names[i / 2][i % 2];

        if (*name && s->dead[*name - 1] && s->has[i / 2][i % 2])
            *name = 0;
    }
}

/*
** Destroys some of the holders, which leaves husks if a destroy keeps the type.
** The first module cannot destroy an entity that has only the other type.
*/
static bool destroy(gone_t *s, rules_rng_t *r)
{
    bridge_edit_t e[GONE_ENTITIES];
    uint32_t n = 0;

    for (uint32_t at = 0; at < GONE_ENTITIES; at++) {
        if (rules_below(r, 6) || !(s->has[at][0] || s->has[at][1]))
            continue;
        e[n++] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[at],
            nullptr };
        end(s, at, s->keeps);
    }
    settle(s, s->keeps);
    s->doomed = 0;
    return (!n || !bridge_write(s->w.h.w, doom_module, e, n));
}

/* What the type takes with it, by its on_unload. */
static void leave(gone_t *s)
{
    for (uint32_t e = 0; e < GONE_ENTITIES; e++) {
        const bool bare = !s->has[e][0] && !s->has[e][1];

        if (s->has[e][GONE_X] && !s->dead[e] && (s->husk[e]
            || s->policy == BRIDGE_DELETE
            || (s->policy == BRIDGE_SWEEP && bare)))
            end(s, e, false);
        s->has[e][GONE_X] = false;
    }
    settle(s, false);
    for (uint32_t i = 0; i < GONE_READY && !s->reloads; i++)
        s->dead[GONE_ENTITIES + i] = true;
    settle(s, false);
}

/* The record of the leave of a value, and how many there are. */
static uint32_t find_told(const gone_t *s, uint32_t e, uint32_t k,
    uint32_t *name)
{
    const plan_record_t *p = plan_heard.r;
    const char told[] = { 't', 'o', 'l', 'd', ' ', (char)('a' + k), '\0' };
    uint32_t n = 0;

    for (uint32_t i = 0; i + 1 < plan_heard.count && i + 1 < PLAN_HEARD; i++) {
        if (strcmp(p[i].text, told) || p[i].arg[1] != (uint32_t)s->ids[e])
            continue;
        n++;
        *name = p[i + 1].arg[1];
    }
    return (n);
}

/* Each value that the step took is told as it was, and each other one stays. */
static bool judge(const gone_t *s, const bool (*had)[2], rules_try_t *t)
{
    for (uint32_t i = 0; i < 2 * GONE_ENTITIES; i++) {
        const uint32_t e = i / 2;
        const uint32_t k = i % 2;
        const uint32_t to = s->names[e][k][0];
        const uint32_t want = to ? (uint32_t)s->ids[to - 1] : 0;
        const bool goes = had[e][k] && !s->has[e][k];
        uint64_t now[2] = {};
        uint32_t name = 0;
        const uint32_t times = find_told(s, e, k, &name);
        const int got = bridge_read_value(s->w.h.w, s->ids[e], s->types[k],
            (bridge_buffer_t){ now, sizeof(now) });

        if (times != goes || (goes && name != want))
            return (kept_fail(t, "policy %u, reload %u: the value %u of the "
                "entity %u is told %u times with the name %u, and the rule "
                "tells it %u times with %u", (uint32_t)s->policy, s->reloads,
                k, e, times, name, goes, want));
        if ((got == 1) != s->has[e][k] || (got == 1 && now[0] != (to
            ? s->ids[to - 1] : 0)))
            return (kept_fail(t, "policy %u, reload %u: the value %u of the "
                "entity %u gives %d and names %u, and the rule says %u",
                (uint32_t)s->policy, s->reloads, k, e, got, (uint32_t)now[0],
                want));
    }
    return (true);
}

static bool take_out(gone_t *s)
{
    const plan_module_t again = { .identity = LEAVES, .file = "planned-two",
        .spawns = GONE_READY, .reload = true };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pb:Y { uint32_t v; }");
    return (s->reloads ? !plan_load(&s->w, &p, &again)
        : !bridge_unload(s->w.h.w, LEAVES));
}

bool doom_unload(rules_rng_t *r, uint32_t *doomed, rules_try_t *t)
{
    static gone_t s;
    bool had[GONE_ENTITIES][2];
    bool ok;

    s = (gone_t){ .policy = BRIDGE_STRIP + rules_below(r, 3),
        .keeps = rules_below(r, 2), .reloads = !rules_below(r, 3) };
    ok = load_both(&s, r) && spawn(&s) && fill(&s, r) && destroy(&s, r);
    for (uint32_t e = 0; e < GONE_ENTITIES; e++)
        memcpy(had[e], s.has[e], sizeof(had[e]));
    plan_forget();
    leave(&s);
    ok = (ok && take_out(&s)) || kept_fail(t, "no world, or its module stays: "
        "%s", plan_heard.error);
    ok = ok && judge(&s, had, t);
    *doomed += s.doomed;
    plan_close(&s.w);
    return (ok);
}
