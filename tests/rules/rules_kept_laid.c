/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** A module declares pb:In, and pb:Out with a field of it. Its new version gives
** pb:In a reference more, and only finds pb:Out: docs/extern/bridge_abi.h.md,
** *A reload*. So pb:Out keeps its 4 bytes. A second module then declares pb:Top
** with a field of pb:Out, and each row keeps the value that it gets.
** pb:In can be an enum that gets a constant more. Then no byte of pb:Out
** changes, so it takes the new enum, and the old one goes.
*/
constexpr uint32_t LAID_ROWS = 16;

static const char *const ID[2] = { "pb:one@0.1.0", "pc:two@0.1.0" };
static const char *const GRANTS[1] = { "pb:Top" };

static void set_budget(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.references = 2 * LAID_ROWS;
}

static bool load(plan_world_t *w, bool gains)
{
    const plan_module_t m[3] = {
        { .identity = ID[0], .file = "planned" },
        { .identity = ID[0], .file = "planned", .reload = true },
        { .identity = ID[1], .file = "planned-two", .grants = GRANTS,
            .grant_count = 1 }
    };
    plan_t p[3] = {};

    plan_add(&p[0], gains ? "t 2 1 4 4 pb:In uint32_t { A = 1 }"
        : "t 1 1 4 4 pb:In { uint32_t a; }");
    plan_add(&p[0], "t 1 1 4 4 pb:Out { In v; }");
    plan_add(&p[1], gains ? "t 2 1 4 4 pb:In uint32_t { A = 1, B = 2 }"
        : "t 1 1 16 8 pb:In { uint32_t a; bridge_ref_clear_t r; }");
    plan_add(&p[1], "f pb:Out 0");
    plan_add(&p[2], "t 1 1 4 4 pb:Top { Out v; }");
    return (!plan_load(w, &p[0], &m[0]) && !plan_load(w, &p[1], &m[1])
        && !plan_load(w, &p[2], &m[2]));
}

bool rules_kept_laid(rules_rng_t *r, rules_try_t *t)
{
    plan_world_t w = { .set = set_budget };
    bridge_edit_t e[LAID_ROWS] = {};
    uint64_t ids[LAID_ROWS] = {};
    uint32_t v[LAID_ROWS];
    bridge_budget_t used = {};
    uint32_t got = 0;
    const bool gains = rules_below(r, 2);
    bool ok = (!plan_open(&w) && load(&w, gains) && !bridge_spawn(w.h.w, ID[1], ids,
        LAID_ROWS)) || kept_fail(t, "no world: %s", plan_heard.error);

    (void)bridge_usage(w.h.w, &used, nullptr);
    ok = ok && (used.types == (gains ? 3 : 4) || kept_fail(t, "%u types "
        "after a reload %s", used.types, gains ? "with a constant more"
        : "that keeps the old layout for 1 holder"));
    for (uint32_t i = 0; ok && i < LAID_ROWS; i++) {
        v[i] = (uint32_t)rules_next(r) | 1u;
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w.h.w,
            GRANTS[0]), ids[i], &v[i] };
    }
    ok = ok && (!bridge_write(w.h.w, ID[1], e, LAID_ROWS)
        || kept_fail(t, "no write: %s", plan_heard.error));
    for (uint32_t i = 0; ok && i < LAID_ROWS; i++) {
        (void)bridge_read_value(w.h.w, ids[i], e[i].type,
            (bridge_buffer_t){ &got, sizeof(got) });
        ok = got == v[i] || kept_fail(t, "row %u of pb:Top has %u, not %u", i,
            got, v[i]);
    }
    plan_close(&w);
    return (ok);
}
