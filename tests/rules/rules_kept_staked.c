/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"

/*
** A module destroys drawn entities. One goes if it carries nothing, or a type
** that the module may write. Each other one stays, and a record counts them,
** in a world with tables only and in one with each storage layout:
** docs/extern/bridge_abi.h.md, *bridge_entity_t*.
*/
constexpr uint32_t STAKED_IDS = 12;
constexpr uint32_t STAKED_READ = 3;
constexpr uint32_t STAKED_TYPES = STAKED_READ + 1;

static const char FIRST[] = "pa:one@0.1.0";
static const char ME[] = "pb:two@0.1.0";
static const char *const NAMES[STAKED_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pb:Mine" };

typedef struct {
    plan_world_t w;
    uint64_t ids[STAKED_IDS];
    uint32_t has[STAKED_IDS];
    bool named[STAKED_IDS];
    bool bare;
} staked_t;

/* The first module asks the destroys of judge, and no failed one stops it. */
static bool load_owner(staked_t *s)
{
    const plan_module_t m = { .identity = FIRST, .file = "planned",
        .failures = BRIDGE_NO_LIMIT };
    plan_t p = {};

    for (uint32_t k = 0; k < STAKED_READ; k++)
        plan_add(&p, "t 1 %u 4 4 %s { uint32_t v; }", s->w.wide ? 1u << k
            : 1, NAMES[k]);
    return (!plan_load(&s->w, &p, &m));
}

/*
** The module reads the first types, and names each drawn entity. A bare one
** names no type.
*/
static bool load_other(staked_t *s)
{
    const plan_module_t m = { .identity = ME, .file = "planned-two" };
    char ids[PLAN_LINE] = "i ";
    char calls[PLAN_LINE] = "c 0 1 ";
    size_t at = 2;
    size_t to = 6;
    plan_t p = {};

    for (uint32_t k = 0; !s->bare && k < STAKED_READ; k++)
        plan_add(&p, "f %s 4", NAMES[k]);
    if (!s->bare)
        plan_add(&p, "t 1 1 4 4 %s { uint32_t v; }", NAMES[STAKED_READ]);
    for (uint32_t k = 0; k < STAKED_IDS; k++) {
        at += (size_t)snprintf(ids + at, sizeof(ids) - at, "%s%u,%u",
            k ? "," : "", (uint32_t)(s->ids[k] >> 32), (uint32_t)s->ids[k]);
        if (s->named[k])
            to += (size_t)snprintf(calls + to, sizeof(calls) - to,
                "%s%u,%u,0,0", to > 6 ? "," : "", (uint32_t)PLAYED_DESTROY,
                k + 1);
    }
    plan_add(&p, "%s", ids);
    plan_add(&p, "a %u -", (uint32_t)BRIDGE_RUN_SHARED);
    if (to > 6)
        plan_add(&p, "%s", calls);
    return (!plan_load(&s->w, &p, &m));
}

/* Each module gives the entities the drawn types that it declares. */
static bool fill(staked_t *s)
{
    const uint32_t value = 1;
    bridge_edit_t e;
    bool ok = true;

    for (uint32_t i = 0; ok && i < STAKED_IDS * STAKED_TYPES; i++) {
        const uint32_t k = i % STAKED_TYPES;

        e = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w,
            NAMES[k]), s->ids[i / STAKED_TYPES], &value };
        ok = !(s->has[i / STAKED_TYPES] >> k & 1) || !bridge_write(s->w.h.w,
            k < STAKED_READ ? FIRST : ME, &e, 1);
    }
    return (ok);
}

static bool judge(const staked_t *s, rules_try_t *t)
{
    static const char KEY[] = "Left as they were: ";
    const char *said = strstr(plan_heard.error, KEY);
    uint32_t told = 0;
    uint32_t left = 0;

    if (said)
        (void)sscanf(said + sizeof(KEY) - 1, "%u", &told);
    for (uint32_t k = 0; k < STAKED_IDS; k++) {
        const bool stays = s->has[k] && !(s->has[k] >> STAKED_READ);
        bridge_edit_t e = { BRIDGE_EDIT_DESTROY, 0, s->ids[k], nullptr };
        const bool is = !bridge_write(s->w.h.w, FIRST, &e, 1);

        left += s->named[k] && stays;
        if (is != (stays || !s->named[k]))
            return (kept_fail(t, "entity %u with the types %x is %s", k,
                s->has[k], is ? "there" : "gone"));
    }
    return (told == left || kept_fail(t, "%u entities stay, and the record "
        "says %u", left, told));
}

bool rules_staked(rules_try_t *t)
{
    static staked_t s;
    rules_rng_t r = { t->seed ^ 0x9159015a3070dd17ull };
    bool ok = true;

    for (uint32_t i = 0; ok && i < 6; i++) {
        s = (staked_t){ .w = { .wide = i % 2 != 0 }, .bare = i > 3 };
        for (uint32_t k = 0; k < STAKED_IDS; k++) {
            s.has[k] = rules_below(&r, 1u << (STAKED_TYPES - s.bare));
            s.named[k] = rules_below(&r, 4) != 0;
        }
        ok = !plan_open(&s.w) && load_owner(&s) && !bridge_spawn(s.w.h.w,
            FIRST, s.ids, STAKED_IDS) && load_other(&s) && fill(&s);
        plan_forget();
        ok = (ok && !bridge_run_phase(s.w.h.w, "update"))
            || kept_fail(t, "no phase: %s", plan_heard.error);
        ok = ok && judge(&s, t);
        plan_close(&s.w);
    }
    return (ok);
}
