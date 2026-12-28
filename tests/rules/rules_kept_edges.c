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
** Each search ends at the last item of its list, and the test build has no byte
** after it. The first type of a world names a type that no module declares. A
** system states no term and no change, and then an attach is none that it
** stated, and a system that runs alone has no order with it. The host names the first type number after the last one, and gives a
** match whose group of BRIDGE_OR goes on after its count. With validate, a
** column of 4 bytes that no system writes gives no warning.
*/
constexpr uint32_t EDGES_TERMS = 4;
constexpr uint32_t EDGES_RUNS = 3;

static const char ME[] = "pa:one@0.1.0";

static void set_checked(host_t *h, void *)
{
    h->cfg.validate = BRIDGE_TRUE;
}

static bool load(plan_world_t *w, uint32_t kinds)
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    for (uint32_t i = 1; i < kinds; i++)
        plan_add(&p, "t 1 1 4 4 pa:T%u { uint32_t v; }", i);
    plan_add(&p, "a %u -", (uint32_t)BRIDGE_RUN_SHARED);
    plan_add(&p, "s present 0.%u.%u - -", (uint32_t)BRIDGE_READ,
        (uint32_t)BRIDGE_AND);
    plan_add(&p, "c 0 2 %u,0,0,1", (uint32_t)PLAYED_ATTACH);
    return (!plan_load(w, &p, &m));
}

/* The first type of a world has a field of a type that is not there. */
static bool try_first(plan_world_t *w, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pa:T0 { Other v; }");
    return ((plan_load(w, &p, &m) && plan_said("says 'Other', which is "
        "neither a type a field can be"))
        || kept_fail(t, "the first type names one that is not there: %s",
            plan_heard.error));
}

/* The first system has no change, and the second one changes a type alone. */
static bool try_alone(plan_world_t *w, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "s update - - -");
    plan_add(&p, "a %u 0", (uint32_t)BRIDGE_RUN_EXCLUSIVE);
    return ((plan_load(w, &p, &m) && plan_said("run in phase 'update', one of "
        "them alone, and their module states no order of them"))
        || kept_fail(t, "a system that runs alone has no order: %s",
            plan_heard.error));
}

static bool try_type(bridge_world_t *w, rules_try_t *t)
{
    const uint32_t count = (uint32_t)bridge_count_types(w);
    const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, count, 1ull << 32 | 1,
        nullptr };
    char text[96];
    uint32_t got;

    snprintf(text, sizeof(text), "it names type %u, which it did not declare",
        count);
    return ((bridge_read_messages(w, count, &got, 4) == -1
        && bridge_write(w, ME, &e, 1) == 1 && plan_said(text))
        || kept_fail(t, "the type number %u is taken: %s", count,
            plan_heard.error));
}

/* The last term of the count is a group of 1, also if the next one is OR. */
static bool try_match(bridge_world_t *w, uint32_t count, rules_try_t *t)
{
    bridge_system_term_t terms[EDGES_TERMS + 1];
    char text[96];
    uint64_t id;

    for (uint32_t i = 0; i <= EDGES_TERMS; i++)
        terms[i] = (bridge_system_term_t){ 0, BRIDGE_READ, i + 1 < count
            ? BRIDGE_AND : BRIDGE_OR, 0 };
    snprintf(text, sizeof(text), "term %u is a group of BRIDGE_OR alone",
        count - 1);
    return ((bridge_match(w, &(bridge_match_t){ terms, count, 0 }, &id, 1)
        == -1 && plan_said(text)) || kept_fail(t, "a match of %u terms does "
        "not say '%s': %s", count, text, plan_heard.error));
}

/* The value has 4 bytes in 1 row, so no word of its column is full. */
static bool try_checked(bridge_world_t *w, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t value = rules_below(r, UINT32_MAX);
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(w, "pa:T0"), 0,
        &value };
    bool ok = !bridge_spawn(w, ME, &e.id, 1) && !bridge_write(w, ME, &e, 1);

    plan_forget();
    for (uint32_t i = 0; ok && i < EDGES_RUNS; i++)
        ok = !bridge_run_phase(w, "present") && !plan_said("wrote a column");
    return (ok || kept_fail(t, "a system that only reads gives: %s",
        plan_heard.error));
}

/* The second run of the actor makes the call, and it is the first to fail. */
static bool try_unstated(bridge_world_t *w, rules_try_t *t)
{
    bool ok = !bridge_run_phase(w, "update");

    plan_forget();
    (void)bridge_run_phase(w, "update");
    return ((ok && plan_said("system 'ca' may not attach 'pa:T0': it is not "
        "among the changes it stated")) || kept_fail(t, "a system with no "
        "change and no term attaches: %s", plan_heard.error));
}

bool rules_kept_edges(rules_rng_t *r, rules_try_t *t)
{
    plan_world_t w = { .wide = true, .set = set_checked };
    bool ok = !plan_open(&w) || kept_fail(t, "no world: %s",
        plan_heard.error);

    ok = ok && try_first(&w, t) && try_alone(&w, t) && (load(&w, 1
        + rules_below(r, 6)) || kept_fail(t, "no load: %s", plan_heard.error))
        && try_type(w.h.w, t) && try_match(w.h.w, 1 + rules_below(r,
            EDGES_TERMS), t)
        && try_checked(w.h.w, r, t) && try_unstated(w.h.w, t);
    plan_close(&w);
    return (ok);
}
