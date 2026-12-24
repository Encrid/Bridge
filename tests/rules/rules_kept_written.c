/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"

constexpr uint32_t LINKED = 8;

static const char ME[] = "aimer:aimer@0.1.0";
static const char *const TYPES[4] = { "aimer:Link", "aimer:Lit",
    "aimer:Near", "aimer:Pad" };

typedef struct {
    plan_world_t w;
    uint64_t ids[LINKED];
    uint32_t types[4];
    uint32_t flips[2];
} written_t;

static bool open_world(written_t *s, rules_try_t *t)
{
    bridge_artifact_t a;

    s->w.wide = true;
    host_state_plain(&a, ME, nullptr);
    host_name_module(&a, "aimer");
    a.cfg.spawns = 64;
    if (plan_open(&s->w) || bridge_load(s->w.h.w, &a)
        || bridge_spawn(s->w.h.w, ME, s->ids, LINKED))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    for (uint32_t k = 0; k < 4; k++)
        s->types[k] = plan_find_type(s->w.h.w, TYPES[k]);
    return (true);
}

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
** The list names the column of each table where a system flipped a toggle,
** and the reader after them finds in each count the bits that are on.
*/
static bool judge(written_t *s, uint32_t since, rules_try_t *t)
{
    const plan_record_t *k = plan_heard.r;
    bridge_changed_t list[64];
    const int n = bridge_read_changes(s->w.h.w, since, list, 64);
    int at;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (!strcmp(k[i].text, "look") && k[i].arg[0] != k[i].arg[1])
            return (kept_fail(t, "the tables count %u toggles on, and %u "
                "are", k[i].arg[0], k[i].arg[1]));
        at = 0;
        while (at < n && (list[at].table != k[i].arg[1]
            || list[at].type != s->types[1]))
            at++;
        if (strcmp(k[i].text, "flip"))
            continue;
        s->flips[strstr(k[i].system, "near") != nullptr]++;
        if (at >= n)
            return (kept_fail(t, "'%s' wrote the toggle of table %u, and the "
                "changes do not list it", k[i].system, k[i].arg[1]));
    }
    return (true);
}

/*
** A write through a target term, or in a walk of a sparse set, marks the
** column and its count of toggles as a write of a span does:
** docs/extern/bridge_abi.h.md, *Storage layouts* and *Changed columns*.
*/
bool rules_written(rules_try_t *t)
{
    static written_t s;
    rules_rng_t r = { t->seed ^ 0x2545f4914f6cdd1dull };
    uint32_t since;
    bool ok;

    s = (written_t){};
    ok = open_world(&s, t);
    for (uint32_t i = 0; ok && i < 32; i++) {
        ok = edit(&s, &r) || kept_fail(t, "a write was refused: %s",
            plan_heard.error);
        since = (uint32_t)bridge_read_tick(s.w.h.w);
        plan_forget();
        ok = ok && (!bridge_run_phase(s.w.h.w, "update") || kept_fail(t,
            "the phase failed: %s", plan_heard.error)) && judge(&s, since, t);
    }
    if (ok && (!s.flips[0] || !s.flips[1]))
        ok = kept_fail(t, "no write through a target, or in a sparse walk");
    plan_close(&s.w);
    return (ok);
}
