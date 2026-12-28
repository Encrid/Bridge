/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** The module that declares pb:Gone unloads. Its policy tells which of the
** entities that carry it go too: docs/extern/bridge_abi.h.md,
** *bridge_on_unload*. An entity that goes ends what names it: a field of
** clear is 0, and a cascade takes its holder. The world takes its own image.
** The module declares pb:More after it, with a policy of its own. An unload
** takes the types from the last one to the first.
*/
constexpr uint32_t ORPHANS_IDS = 10;
constexpr uint32_t ORPHANS_WORLDS = 8;
constexpr uint32_t ORPHANS_CROWD = 300;

static const char ME[] = "pa:one@0.1.0";
static const char OTHER[] = "pb:two@0.1.0";

enum orphans_type { HAS_STAY, HAS_GONE, HAS_MORE };

/* A name is the place of an entity plus 1, and 0 for none. */
typedef struct {
    plan_world_t w;
    enum bridge_on_unload policy[3];
    uint64_t ids[ORPHANS_IDS];
    bool has[ORPHANS_IDS][3];
    uint32_t names[ORPHANS_IDS][2][2];
    bool dead[ORPHANS_IDS];
    bool leads;
    uint32_t cleared;
    uint32_t followed;
} orphans_t;

/* 2 seeds give the type that goes each policy in each storage. */
static bool open_world(orphans_t *s, rules_rng_t *r, uint32_t turn)
{
    static const enum bridge_storage STORAGES[3] = { BRIDGE_TABLE,
        BRIDGE_SPARSE_SET, BRIDGE_DIRECT_INDEXED };
    const plan_module_t m[2] = { { .identity = ME, .file = "planned" },
        { .identity = OTHER, .file = "planned-two" } };
    plan_t p[2] = {};

    s->leads = turn % 2;
    s->policy[HAS_GONE] = (enum bridge_on_unload)(1 + turn % 3);
    s->policy[HAS_MORE] = (enum bridge_on_unload)(1 + turn / 9 % 3);
    plan_add(&p[0], "t 1 %u 16 8 pa:Stay { bridge_ref_clear_t a; "
        "bridge_ref_cascade_t b; }", STORAGES[rules_below(r, 3)]);
    plan_add(&p[1], "p %u", s->policy[HAS_GONE]);
    plan_add(&p[1], "t 1 %u 16 8 pb:Gone { bridge_ref_clear_t a; "
        "bridge_ref_clear_t b; }", STORAGES[turn / 3 % 3]);
    plan_add(&p[1], "p %u", s->policy[HAS_MORE]);
    plan_add(&p[1], "t 1 %u 12 4 pb:More { bridge_text_t s; uint32_t v; }",
        STORAGES[rules_below(r, 3)]);
    s->w.wide = true;
    return (!plan_open(&s->w) && !plan_load(&s->w, &p[0], &m[0])
        && !plan_load(&s->w, &p[1], &m[1])
        && !bridge_spawn(s->w.h.w, ME, s->ids, ORPHANS_IDS));
}

/*
** The first entity carries only the type that goes. In 1 world of 2, the second
** one carries only the type that goes before it, and the third one names it in a
** field of cascade.
*/
static bool fill(orphans_t *s, rules_rng_t *r, uint32_t k)
{
    static const char *const NAMES[3] = { "pa:Stay", "pb:Gone",
        "pb:More" };
    uint64_t values[ORPHANS_IDS][3] = {};
    bridge_edit_t e[ORPHANS_IDS];
    uint32_t n = 0;

    for (uint32_t i = 0; i < ORPHANS_IDS; i++) {
        s->has[i][k] = i ? rules_below(r, 6) >= 2 + 2 * (k == HAS_GONE)
            : k == HAS_GONE;
        if (s->leads && (i == 1 || (i == 2 && k == HAS_STAY)))
            s->has[i][k] = k == (i == 1 ? HAS_MORE : HAS_STAY);
        for (uint32_t f = 0; s->has[i][k] && k < HAS_MORE && f < 2; f++) {
            s->names[i][k][f] = s->leads && i == 2 && f == 1
                && k == HAS_STAY ? 2 : rules_below(r, ORPHANS_IDS + 1);
            values[i][f] = s->names[i][k][f] ? s->ids[s->names[i][k][f] - 1]
                : 0;
        }
        if (k == HAS_MORE)
            values[i][0] = (uint64_t)(1 + rules_below(r, 12)) << 32 | 12;
        if (s->has[i][k])
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
                s->w.h.w, NAMES[k]), s->ids[i], values[i] };
    }
    return (!n || !bridge_write(s->w.h.w, k ? OTHER : ME, e, n));
}

/* Each entity that the policy takes goes, then each cascade that names one. */
static void unload(orphans_t *s, enum orphans_type k)
{
    bool more = true;
    bool others;

    for (uint32_t i = 0; i < ORPHANS_IDS; i++) {
        others = s->has[i][HAS_STAY] || s->has[i][HAS_GONE + HAS_MORE - k];
        s->dead[i] |= s->has[i][k] && (s->policy[k] == BRIDGE_DELETE
            || (s->policy[k] == BRIDGE_SWEEP && !others));
        s->has[i][k] = false;
    }
    while (more) {
        more = false;
        for (uint32_t i = 0; i < ORPHANS_IDS; i++) {
            const uint32_t name = s->names[i][HAS_STAY][1];

            if (s->dead[i] || !s->has[i][HAS_STAY] || !name
                || !s->dead[name - 1])
                continue;
            s->dead[i] = true;
            s->followed++;
            more = true;
        }
    }
}

/* The fields that name a dead entity are 0, and each field takes an entry. */
static uint32_t count_fields(orphans_t *s)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < ORPHANS_IDS; i++)
        for (uint32_t f = 0; f < 2; f++) {
            uint32_t *name = &s->names[i][HAS_STAY][f];

            if (s->dead[i] || !s->has[i][HAS_STAY])
                continue;
            n++;
            if (*name && s->dead[*name - 1]) {
                s->cleared++;
                *name = 0;
            }
        }
    return (n);
}

static bool judge(orphans_t *s, rules_try_t *t)
{
    const uint32_t type = plan_find_type(s->w.h.w, "pa:Stay");
    const uint32_t fields = count_fields(s);
    bridge_budget_t used;

    for (uint32_t i = 0; i < ORPHANS_IDS; i++) {
        const int want = s->dead[i] ? BRIDGE_READ_DEAD : s->has[i][HAS_STAY];
        uint64_t now[2] = {};
        const int got = bridge_read_value(s->w.h.w, s->ids[i], type,
            (bridge_buffer_t){ now, sizeof(now) });

        if (got != want)
            return (kept_fail(t, "entity %u gives %d, and the model %d", i,
                got, want));
        for (uint32_t f = 0; want == 1 && f < 2; f++) {
            const uint32_t name = s->names[i][HAS_STAY][f];

            if (now[f] != (name ? s->ids[name - 1] : 0))
                return (kept_fail(t, "field %u of entity %u is %llx, and the "
                    "model names %u", f, i, (unsigned long long)now[f],
                    name));
        }
    }
    (void)bridge_usage(s->w.h.w, &used, nullptr);
    if (used.heap)
        return (kept_fail(t, "%lld bytes of the heap are in use, and no type "
            "has a list", (long long)used.heap));
    return (used.references == fields || kept_fail(t, "%lld references are in "
        "use, and the model has %u", (long long)used.references, fields));
}

/*
** Up to 300 entities carry a type that a destroy keeps. The unload deletes
** each one, and all of them stay as husks that hold only that type. So 1
** barrier fills a table that is new.
*/
static bool try_crowd(orphans_t *s, rules_rng_t *r, rules_try_t *t)
{
    static uint64_t ids[ORPHANS_CROWD];
    static uint32_t values[ORPHANS_CROWD];
    static bridge_edit_t e[2][ORPHANS_CROWD];
    const plan_module_t m[2] = { { .identity = ME, .file = "planned",
        .spawns = ORPHANS_CROWD }, { .identity = OTHER,
        .file = "planned-two" } };
    const uint32_t count = 1 + rules_below(r, ORPHANS_CROWD);
    bridge_world_t *w;
    plan_t p[2] = {};
    bool ok;

    *s = (orphans_t){ .w = { .wide = true } };
    plan_add(&p[0], "t 9 1 4 4 pa:Stay { uint32_t v; }");
    plan_add(&p[1], "p %u", (uint32_t)BRIDGE_DELETE);
    plan_add(&p[1], "t %u 1 4 4 pb:Gone { uint32_t v; }", 1 + 8
        * rules_below(r, 2));
    ok = !plan_open(&s->w) && !plan_load(&s->w, &p[0], &m[0])
        && !plan_load(&s->w, &p[1], &m[1]);
    w = s->w.h.w;
    ok = ok && !bridge_spawn(w, ME, ids, count);
    for (uint32_t i = 0; ok && i < count; i++) {
        values[i] = rules_below(r, 1000);
        for (uint32_t k = 0; k < 2; k++)
            e[k][i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w,
                k ? "pb:Gone" : "pa:Stay"), ids[i], &values[i] };
    }
    ok = (ok && !bridge_write(w, ME, e[0], count) && !bridge_write(w, OTHER,
        e[1], count)) || kept_fail(t, "no crowd: %s", plan_heard.error);
    plan_forget();
    ok = ok && ((!bridge_unload(w, OTHER) && !plan_heard.error[0])
        || kept_fail(t, "the unload says \"%s\"", plan_heard.error));
    for (uint32_t i = 0; ok && i < count; i++) {
        uint32_t now = UINT32_MAX;

        ok = (bridge_read_value(w, ids[i], plan_find_type(w, "pa:Stay"),
            (bridge_buffer_t){ &now, sizeof(now) }) == 1 && now == values[i])
            || kept_fail(t, "husk %u of %u holds %u, and not %u", i, count,
                now, values[i]);
    }
    ok = ok && kept_give(&s->w, &s->w, t);
    plan_close(&s->w);
    return (ok);
}

bool rules_orphans(rules_try_t *t)
{
    static orphans_t s;
    static uint32_t cleared;
    static uint32_t followed;
    rules_rng_t r = { t->seed ^ 0x1f83d9abfb41bd6bull };
    bool ok = true;

    for (uint32_t i = 0; ok && i < ORPHANS_WORLDS; i++) {
        s = (orphans_t){};
        ok = (open_world(&s, &r, (uint32_t)t->seed
            * ORPHANS_WORLDS + i) && fill(&s, &r, HAS_STAY)
            && fill(&s, &r, HAS_GONE) && fill(&s, &r, HAS_MORE)) || kept_fail(t, "no world: %s",
            plan_heard.error);
        if (ok) {
            unload(&s, HAS_MORE);
            unload(&s, HAS_GONE);
            ok = !bridge_unload(s.w.h.w, OTHER) || kept_fail(t, "no unload: "
                "%s", plan_heard.error);
        }
        ok = ok && judge(&s, t) && kept_give(&s.w, &s.w, t);
        plan_close(&s.w);
        cleared += s.cleared;
        followed += s.followed;
    }
    ok = ok && try_crowd(&s, &r, t);
    rules_need("a name that an unload clears", cleared);
    rules_need("a cascade that an unload starts", followed);
    return (ok);
}
