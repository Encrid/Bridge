/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_filtered.h"

constexpr uint32_t REST_MOST = 1u << 30;

static const char *const PHASES[2] = { "update", "later" };

static void set(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.phases = PHASES;
    h->cfg.phase_count = 2;
}

/* Runs the system after so many ticks with no run. It walks so many rows. */
static bool run(plan_world_t *w, uint32_t rest, uint32_t rows,
    rules_try_t *t)
{
    static uint32_t last;
    const plan_record_t *k = nullptr;

    if (rest && !kept_pass(w, last + rest, t))
        return (false);
    last = (uint32_t)bridge_read_tick(w->h.w);
    plan_forget();
    if (bridge_run_phase(w->h.w, "later"))
        return (kept_fail(t, "no phase: %s", plan_heard.error));
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        if (!strcmp(plan_heard.r[i].text, "ran"))
            k = &plan_heard.r[i];
    return ((k && k->arg[0] == rows) || kept_fail(t, "after %u ticks with no "
        "run, a system walks %d rows, and %u changed or are too old", rest,
        k ? (int)k->arg[0] : -1, rows));
}

/*
** A system with a term of BRIDGE_CHANGED did not run for exactly 2^30 ticks,
** and nothing changed: it walks no row. After 1 tick more, it walks each one:
** docs/extern/bridge_abi.h.md, *Changed columns*.
*/
bool filtered_rest(rules_try_t *t)
{
    static plan_world_t w;
    const plan_module_t m = { .identity = "pa:one@0.1.0", .file = "planned" };
    const uint32_t value = 7;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &value };
    plan_t p = {};
    bool ok;

    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "s later 0.%u.%u - -", (uint32_t)BRIDGE_READ,
        (uint32_t)BRIDGE_CHANGED);
    w = (plan_world_t){ .set = set, .wide = true };
    ok = !plan_open(&w) && !plan_load(&w, &p, &m)
        && !bridge_spawn(w.h.w, m.identity, &e.id, 1);
    e.type = ok ? plan_find_type(w.h.w, "pa:T0") : 0;
    ok = (ok && !bridge_write(w.h.w, m.identity, &e, 1)) || kept_fail(t,
        "no world for a rest: %s", plan_heard.error);
    ok = ok && run(&w, 0, 1, t) && run(&w, REST_MOST, 0, t)
        && run(&w, REST_MOST + 1, 1, t);
    plan_close(&w);
    return (ok);
}
