/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** A module declares pb:In, and pb:Out with a field of it. Its new version gives
** pb:In a reference more, and declares pb:Out again or only finds it. If it
** only finds it, pb:Out would keep the old pb:In, which has no description any
** more. So that reload is refused: docs/extern/bridge_abi.h.md, *When a type
** changes*. pb:In can be an enum that gets a constant more. Then no byte of
** pb:Out changes, so it takes the new enum, and the old one goes. A second
** module then declares pb:Top with a field of pb:Out, and each row has the
** value that it gets, also by the descriptions.
*/
constexpr uint32_t LAID_ROWS = 16;

static const char *const ID[2] = { "pb:one@0.1.0", "pc:two@0.1.0" };
static const char *const GRANTS[1] = { "pb:Top" };

static void set_budget(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.references = 2 * LAID_ROWS;
}

static bool load(plan_world_t *w, bool gains, bool again, rules_try_t *t)
{
    static const char WANT[] = "type 'pb:Out' has a field of 'pb:In', which "
        "has another component layout here, and no module of the reload "
        "declares 'pb:Out' again";
    const plan_module_t m[3] = {
        { .identity = ID[0], .file = "planned", .guarded = true },
        { .identity = ID[0], .file = "planned", .guarded = true,
            .reload = true },
        { .identity = ID[1], .file = "planned-two", .grants = GRANTS,
            .grant_count = 1 }
    };
    const char *const laid = again && !gains ? "16 8" : "4 4";
    plan_t p[3] = {};
    int got;

    plan_add(&p[0], gains ? "t 2 1 4 4 pb:In uint32_t { A = 1 }"
        : "t 1 1 4 4 pb:In { uint32_t a; }");
    plan_add(&p[0], "t 1 1 4 4 pb:Out { In v; }");
    plan_add(&p[1], gains ? "t 2 1 4 4 pb:In uint32_t { A = 1, B = 2 }"
        : "t 1 1 16 8 pb:In { bridge_ref_clear_t r; uint32_t a; }");
    plan_add(&p[1], again ? "t 1 1 %s pb:Out { In v; }" : "f pb:Out 0", laid);
    plan_add(&p[2], "t 1 1 %s pb:Top { Out v; }", laid);
    if (plan_load(w, &p[0], &m[0]))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    plan_forget();
    got = plan_load(w, &p[1], &m[1]);
    if (!got != (gains || again) || (got && !plan_said(WANT)))
        return (kept_fail(t, "a reload that %s pb:Out gives %d: %s", again
            ? "declares" : "finds", got, plan_heard.error));
    return (!plan_load(w, &p[2], &m[2]) || kept_fail(t, "no pb:Top: %s",
        plan_heard.error));
}

/* Each row gets a number at the place of the field, and has it there. */
static bool fill(plan_world_t *w, uint32_t at, rules_rng_t *r, rules_try_t *t)
{
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(w->h.w,
        GRANTS[0]), 0, nullptr };
    uint64_t ids[LAID_ROWS];
    uint32_t v[LAID_ROWS];
    uint32_t value[4] = {};
    uint32_t got[4] = {};
    bool ok = !bridge_spawn(w->h.w, ID[1], ids, LAID_ROWS);

    e.value = value;
    for (uint32_t i = 0; ok && i < LAID_ROWS; i++) {
        v[i] = value[at / 4] = (uint32_t)rules_next(r) | 1u;
        e.id = ids[i];
        ok = !bridge_write(w->h.w, ID[1], &e, 1);
    }
    if (!ok)
        return (kept_fail(t, "no write: %s", plan_heard.error));
    for (uint32_t i = 0; ok && i < LAID_ROWS; i++) {
        (void)bridge_read_value(w->h.w, ids[i], e.type, (bridge_buffer_t){
            got, sizeof(got) });
        ok = got[at / 4] == v[i] || kept_fail(t, "row %u of pb:Top has %u, "
            "not %u", i, got[at / 4], v[i]);
    }
    return (ok);
}

bool rules_kept_laid(rules_rng_t *r, rules_try_t *t)
{
    static uint32_t seen;
    plan_world_t w = { .set = set_budget };
    bridge_budget_t used = {};
    const bool gains = rules_below(r, 2);
    const bool again = rules_below(r, 2);
    const uint32_t want = !gains && again ? 8 : 0;
    kept_places_t p;
    bool ok = !plan_open(&w) && load(&w, gains, again, t);

    (void)bridge_usage(w.h.w, &used, nullptr);
    ok = ok && (used.types == 3 || kept_fail(t, "%u types after a reload %s",
        used.types, gains ? "with a constant more" : "with a new layout"));
    if (ok && (!kept_find_named(w.h.w, GRANTS[0], gains ? "v" : "a", &p)
        || p.count != 1 || p.at[0] != want))
        ok = kept_fail(t, "the descriptions give %u places of the field, and "
            "the first at %u and not %u", p.count, p.at[0], want);
    ok = ok && fill(&w, want, r, t);
    seen += !gains && !again;
    rules_need("a reload that only finds a type of a changed field", seen);
    plan_close(&w);
    return (ok);
}
