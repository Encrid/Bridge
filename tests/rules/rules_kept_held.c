/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** The first module declares pb:In, and the second one pb:Out, which has a field
** of it. A reload moves pb:In to another storage layout, and no struct changes:
** docs/extern/bridge_abi.h.md, *A reload*. So a third module can declare pb:Out
** later, a reload can give it a field more, and the first module can go. The
** world takes its own image after each step, and pb:Out keeps its value. The
** first module can have pb:Out too, stated before pb:In or after it. The type
** that moves can also be pb:In0, 1 level deeper. At the end, no type is left.
*/
static const char *const ID[3] = { "pa:one@0.1.0", "pb:two@0.1.0",
    "pc:three@0.1.0" };
static const char *const FILES[3] = { "planned", "planned-two",
    "planned-three" };
static const char *const GRANTS[3] = { "pb:In0", "pb:In",
    "pb:Out" };

typedef struct {
    enum bridge_storage was;
    enum bridge_storage now;
    bool both;
    bool early;
    bool deep;
} held_t;

static void set_budget(host_t *h, void *ud)
{
    (void)ud;
    h->cfg.budget.sparse_sets = 2;
    h->cfg.budget.direct_indexed = 2;
}

/* The type that moves, and pb:In that has a field of it if it is pb:In0. */
static void state_moved(const held_t *h, bool now, plan_t *p)
{
    plan_add(p, "t 1 %u 4 4 pb:In%s { uint32_t a; }", now ? h->now : h->was,
        h->deep ? "0" : "");
    if (h->deep)
        plan_add(p, "t 1 1 4 4 pb:In { In0 b; }");
}

/* The plan of module k: the first one is of the reload with the new storage. */
static void state(const held_t *h, uint32_t k, bool now, plan_t *p,
    plan_module_t *m)
{
    static const char OUT[] = "t 1 1 4 4 pb:Out { In v; }";
    const bool early = !k && h->both && now && h->early;

    *p = (plan_t){};
    *m = (plan_module_t){ .identity = ID[k], .file = FILES[k],
        .grants = GRANTS, .grant_count = k == 1 ? 0 : 3, .reload = now };
    if (early)
        plan_add(p, OUT);
    if (!k)
        state_moved(h, now, p);
    if (k == 1 && now)
        plan_add(p, "t 1 1 8 4 pb:Out { In v; uint32_t b; }");
    else if ((k || h->both) && !early)
        plan_add(p, OUT);
    plan_add(p, "s update - - -");
}

static bool reload(const held_t *h, plan_world_t *w, uint32_t k,
    rules_try_t *t)
{
    static plan_stated_t made;
    static plan_t p;
    plan_module_t m;

    state(h, k, true, &p, &m);
    plan_state(&made, w, &p, &m);
    return ((!bridge_reload(w->h.w, &made.a, 1)
        && !bridge_run_phase(w->h.w, "update"))
        || kept_fail(t, "no reload of '%s' from storage %u to %u: %s", ID[k],
            h->was, h->now, plan_heard.error));
}

static bool load(const held_t *h, plan_world_t *w, uint32_t k,
    rules_try_t *t)
{
    static plan_t p;
    plan_module_t m;

    state(h, k, false, &p, &m);
    return ((!plan_load(w, &p, &m) && !bridge_run_phase(w->h.w, "update"))
        || kept_fail(t, "no load of '%s' with a move from storage %u to %u: "
            "%s", ID[k], h->was, h->now, plan_heard.error));
}

/* An entity of the second module has pb:Out. */
static bool give(plan_world_t *w, uint64_t *id, rules_try_t *t)
{
    static const uint32_t value = 7;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &value,
        .type = plan_find_type(w->h.w, GRANTS[2]) };
    const bool ok = !bridge_spawn(w->h.w, ID[1], &e.id, 1)
        && !bridge_write(w->h.w, ID[1], &e, 1);

    *id = e.id;
    return (ok || kept_fail(t, "no value: %s", plan_heard.error));
}

/* The world takes its own image, and the value stays. */
static bool pass(plan_world_t *w, uint64_t id, rules_try_t *t)
{
    uint32_t got[2] = {};

    if (!kept_carry(w, w, -1, t))
        return (false);
    (void)bridge_read_value(w->h.w, id, plan_find_type(w->h.w, GRANTS[2]),
        (bridge_buffer_t){ got, sizeof(got) });
    return ((got[0] == 7 && !got[1]) || kept_fail(t, "pb:Out has %u and %u "
        "after a move of its field", got[0], got[1]));
}

static bool leave(plan_world_t *w, rules_try_t *t)
{
    bridge_budget_t used = {};
    const bool ok = !bridge_unload(w->h.w, ID[1])
        && !bridge_usage(w->h.w, &used, nullptr) && !used.types;

    return (ok || kept_fail(t, "%u types stay with no module: %s",
        used.types, plan_heard.error));
}

/*
** The module of pb:In and pb:Also goes, and pb:Out has a field of each. The
** first module then declares the 2 with another storage layout, and none of its
** own types any more. So 2 old types end in 1 reload, wherever the end of its
** own types put them in the list of the world.
*/
static bool try_two(uint32_t own, rules_try_t *t)
{
    static const char *const MAY[3] = { "pb:In", "pb:Also", "pb:Out" };
    plan_world_t w = { .set = set_budget };
    bridge_budget_t used = {};
    bool ok = !plan_open(&w);

    for (uint32_t i = 0; ok && i < 4; i++) {
        const uint32_t k = i % 3;
        const plan_module_t m = { .identity = ID[k], .file = FILES[k],
            .grants = MAY, .grant_count = k == 1 ? 0 : 3, .reload = i == 3 };
        plan_t p = {};

        for (uint32_t n = 0; !i && n < own; n++)
            plan_add(&p, "t 1 1 4 4 pa:S%u { uint32_t a; }", n);
        if (i % 2) {
            plan_add(&p, "t 1 %u 4 4 pb:In { uint32_t a; }", i);
            plan_add(&p, "t 1 %u 4 4 pb:Also { uint32_t a; }", i);
        }
        if (i == 2)
            plan_add(&p, "t 1 1 8 4 pb:Out { In v; Also w; }");
        plan_add(&p, "s update - - -");
        ok = !plan_load(&w, &p, &m) && (i != 2 || !bridge_unload(w.h.w, ID[1]));
    }
    ok = ok && !bridge_run_phase(w.h.w, "update")
        && !bridge_usage(w.h.w, &used, nullptr);
    plan_close(&w);
    if (!ok)
        return (kept_fail(t, "no reload over 2 types with no module: %s",
            plan_heard.error));
    return (used.types == 3 || kept_fail(t, "%u types after a reload over 2 "
        "with no module, and %u of its own that end", used.types, own));
}

/*
** A load is refused after its init, as it accepts a loss that it does not have.
** Its shutdown then finds a type of the first module, which goes next. A module
** that is refused holds no type, so none is left.
*/
static bool try_found(rules_try_t *t)
{
    static const char *const FINDS[1] = { "pa:Pos" };
    const plan_module_t m[2] = { { .identity = ID[0], .file = FILES[0] },
        { .identity = ID[1], .file = FILES[1], .reads = FINDS,
        .read_count = 1, .losses = FINDS, .loss_count = 1 } };
    plan_world_t w = {};
    plan_t p[2] = {};
    bridge_budget_t used = {};
    bool ok = !plan_open(&w);

    plan_add(&p[0], "t 1 1 4 4 pa:Pos { uint32_t v; }");
    plan_add(&p[1], "h 1 1 1");
    ok = ok && !plan_load(&w, &p[0], &m[0]) && plan_load(&w, &p[1], &m[1])
        && plan_said("it accepts the loss of 'pa:Pos'")
        && !bridge_unload(w.h.w, ID[0])
        && !bridge_usage(w.h.w, &used, nullptr) && !used.types;
    ok = ok || kept_fail(t, "%u types after a refused load whose shutdown "
        "finds one: %s", used.types, plan_heard.error);
    plan_close(&w);
    return (ok);
}

/*
** 2 modules hear the messages of the first one, and 1 of them goes: the one
** that came first or the last one. The other still hears each message once, and
** the one that went hears none: docs/extern/bridge_abi.h.md, *Messages*.
*/
static bool try_unheard(uint32_t goes, rules_try_t *t)
{
    static const char *const SENT[1] = { "pa:Sent" };
    static const uint32_t VALUE = 7;
    plan_world_t w = {};
    bridge_edit_t e = { .kind = BRIDGE_EDIT_SEND, .value = &VALUE };
    bool ok = !plan_open(&w);

    for (uint32_t k = 0; ok && k < 3; k++) {
        const plan_module_t m = { .identity = ID[k], .file = FILES[k],
            .grants = SENT, .grant_count = k != 0 };
        plan_t p = {};

        plan_add(&p, k ? "f pa:Sent 4" : "t 1 %u 4 4 pa:Sent { uint32_t a; }",
            (uint32_t)BRIDGE_MESSAGE);
        plan_add(&p, k ? "o 8 0.1.1 - - 0" : "s update - - -");
        ok = !plan_load(&w, &p, &m);
    }
    ok = ok && !bridge_unload(w.h.w, ID[goes]);
    plan_forget();
    e.type = ok ? plan_find_type(w.h.w, SENT[0]) : 0;
    ok = (ok && !bridge_write(w.h.w, ID[0], &e, 1)
        && !bridge_run_phase(w.h.w, "update")) || kept_fail(t, "no message "
        "after the unload of a hearer: %s", plan_heard.error);
    plan_close(&w);
    return (ok && ((plan_count_said("heard a", ID[3 - goes]) == 1
        && !plan_count_said("heard a", ID[goes])) || kept_fail(t, "'%s' went, "
            "and '%s' hears a message %u times", ID[goes], ID[3 - goes],
            plan_count_said("heard a", ID[3 - goes]))));
}

bool rules_kept_held(rules_rng_t *r, rules_try_t *t)
{
    static const enum bridge_storage KEPT[3] = { BRIDGE_TABLE,
        BRIDGE_SPARSE_SET, BRIDGE_DIRECT_INDEXED };
    const uint32_t from = rules_below(r, 3);
    const held_t h = { KEPT[from], KEPT[(from + 1 + rules_below(r, 2)) % 3],
        rules_below(r, 2), rules_below(r, 2), rules_below(r, 2) };
    const uint32_t own = rules_below(r, 6);
    plan_world_t w = { .set = set_budget };
    uint64_t id = 0;
    bool ok = !plan_open(&w) && load(&h, &w, 0, t) && load(&h, &w, 1, t)
        && give(&w, &id, t) && reload(&h, &w, 0, t) && pass(&w, id, t)
        && load(&h, &w, 2, t) && pass(&w, id, t);

    ok = ok && !bridge_unload(w.h.w, ID[2])
        && (h.both || reload(&h, &w, 1, t)) && pass(&w, id, t)
        && !bridge_unload(w.h.w, ID[0])
        && (!h.both || reload(&h, &w, 1, t)) && pass(&w, id, t)
        && leave(&w, t);
    plan_close(&w);
    if (!ok && !t->why[0])
        return (kept_fail(t, "no unload: %s", plan_heard.error));
    return (ok && try_two(own, t) && try_found(t) && try_unheard(1, t)
        && try_unheard(2, t));
}
