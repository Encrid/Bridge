/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

static const char ME[] = "aimer:aimer@0.1.0";

/* Attaches or detaches 6 random types of random entities. */
static bool edit(written_t *s, rules_rng_t *r)
{
    bridge_edit_t e[6];
    uint64_t value[6];
    uint32_t k;

    for (uint32_t i = 0; i < 6; i++) {
        k = rules_below(r, 4);
        value[i] = s->ids[rules_below(r, LINKED)];
        e[i] = (bridge_edit_t){ rules_below(r, 3) ? BRIDGE_EDIT_ATTACH
            : BRIDGE_EDIT_DETACH, s->types[k], s->ids[rules_below(r,
            LINKED)], &value[i] };
    }
    return (!bridge_write(s->w.h.w, ME, e, 6));
}

/*
** A system runs alone, writes a type, and destroys the entities of its walk. In
** the next run its walk is empty, so it changes no table. One that its terms
** pass by has the type too.
*/
static bool judge_idle(rules_rng_t *r, rules_try_t *t)
{
    static const uint32_t zero;
    static const plan_module_t m = { .identity = "pa:one@0.1.0",
        .file = "planned" };
    const uint32_t count = 1 + rules_below(r, 4);
    plan_world_t w = { .wide = true };
    bridge_changed_t list[8];
    bridge_edit_t e[2] = { { .kind = BRIDGE_EDIT_ATTACH, .value = &zero },
        { .kind = BRIDGE_EDIT_ATTACH, .value = &zero } };
    plan_t p = {};
    uint32_t since;
    bool ok;

    plan_add(&p, "n 2");
    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "t 1 1 4 4 pa:T1 { uint32_t v; }");
    plan_add(&p, "k update %u 0.2.1,1.1.%u - -", BRIDGE_RUN_EXCLUSIVE,
        BRIDGE_NOT);
    ok = !plan_open(&w) && !plan_load(&w, &p, &m);
    for (uint32_t i = 0; ok && i <= count; i++) {
        e[0].type = plan_find_type(w.h.w, "pa:T0");
        e[1].type = plan_find_type(w.h.w, "pa:T1");
        ok = !bridge_spawn(w.h.w, m.identity, &e[0].id, 1);
        e[1].id = e[0].id;
        ok = ok && !bridge_write(w.h.w, m.identity, e, 1 + (i == count));
    }
    ok = ok && !bridge_run_phase(w.h.w, "update");
    since = (uint32_t)bridge_read_tick(w.h.w);
    ok = ok && bridge_read_value(w.h.w, e[0].id, e[0].type,
        (bridge_buffer_t){}) == 1 && !bridge_run_phase(w.h.w, "update")
        && !bridge_read_changes(w.h.w, since, list, 8);
    plan_close(&w);
    return (ok || kept_fail(t, "a system that walks nothing changes a table: "
        "%s", plan_heard.error));
}

/*
** A write through a target term, or in a walk of a sparse set, marks the
** column and its count of toggles as a write of a span does:
** docs/extern/bridge_abi.h.md, *Storage layouts* and *Changed columns*. So
** does an exclusive system that destroys each entity of its walk.
*/
bool rules_written(rules_try_t *t)
{
    static written_t s;
    rules_rng_t r = { t->seed ^ 0x2545f4914f6cdd1dull };
    uint32_t since;
    bool ok;

    s = (written_t){};
    ok = written_open(&s, t);
    for (uint32_t i = 0; ok && i < 32; i++) {
        ok = edit(&s, &r) || kept_fail(t, "a write was refused: %s",
            plan_heard.error);
        since = (uint32_t)bridge_read_tick(s.w.h.w);
        plan_forget();
        ok = ok && (!bridge_run_phase(s.w.h.w, "update") || kept_fail(t,
            "the phase failed: %s", plan_heard.error))
            && written_judge(&s, since, t) && written_end(&s, &r, t);
    }
    if (ok && (!s.flips[0] || !s.flips[1] || !s.flips[2]))
        ok = kept_fail(t, "no write through a target, or in a sparse walk");
    plan_close(&s.w);
    plan_close(&s.peer);
    return (ok && judge_idle(&r, t));
}
