/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"
#include "rules_kept_exact.h"

/*
** A type stays in the world after its declarer unloads, while a module that
** found it holds it: docs/extern/bridge_abi.h.md, *find*. Each value of it
** goes, and so does its text. A peer takes the image of that world. Then the
** same entity gets the same text again, which takes the same place of the
** heap. A peer that takes what changed since the image has the text too.
*/
constexpr uint32_t ORPHANED_TEXT = 32;

static const char ONE[] = "pa:one@0.1.0";
static const char TWO[] = "pb:two@0.1.0";

/* A head of a list, and its items after it. */
typedef struct {
    uint32_t at;
    uint32_t count;
    char text[ORPHANED_TEXT];
} orphaned_t;

static bool open_orphaned(plan_world_t *w, uint32_t i, const plan_t *p)
{
    static const char *const NAMES[1] = { "pa:Text" };
    const plan_module_t one = { .identity = ONE, .file = i ? "planned-two"
        : "planned" };
    const plan_module_t two = { .identity = TWO, .file = i ? "planned-four"
        : "planned-three", .grants = NAMES, .grant_count = 1 };

    w[i] = (plan_world_t){ .wide = true };
    return (!plan_open(&w[i]) && !plan_load(&w[i], &p[0], &one)
        && !plan_load(&w[i], &p[1], &two));
}

/* The entity gets the text, and a value of the module that stays. */
static bool give(bridge_world_t *w, uint64_t id, uint32_t count)
{
    orphaned_t v = { .at = 8, .count = count };
    const bridge_edit_t e[2] = {
        { BRIDGE_EDIT_ATTACH, plan_find_type(w, "pa:Text"), id, &v },
        { BRIDGE_EDIT_ATTACH, plan_find_type(w, "pb:N"), id, &count }
    };

    memset(v.text, 'x', sizeof(v.text));
    return (!bridge_write(w, TWO, e, 2) && !bridge_run_phase(w, "update"));
}

bool kept_orphaned(rules_rng_t *r, rules_try_t *t)
{
    static const uint32_t KEPT[3] = { BRIDGE_TABLE, BRIDGE_SPARSE_SET,
        BRIDGE_DIRECT_INDEXED };
    const uint32_t count = 1 + rules_below(r, ORPHANED_TEXT);
    plan_world_t w[2] = {};
    plan_t p[2] = {};
    int64_t since;
    uint64_t id;
    bool ok = true;

    plan_add(&p[0], "p %u", 1 + rules_below(r, 2));
    plan_add(&p[0], "t 1 %u 8 4 pa:Text { bridge_text_t s; }",
        KEPT[rules_below(r, 3)]);
    plan_add(&p[1], "t 1 1 4 4 pb:N { uint32_t v; }");
    plan_add(&p[1], "f pa:Text 8");
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = open_orphaned(w, i, p);
    ok = ok && !bridge_spawn(w[0].h.w, TWO, &id, 1)
        && give(w[0].h.w, id, count) && kept_carry(&w[0], &w[1], -1, t)
        && !bridge_run_phase(w[0].h.w, "update")
        && !bridge_unload(w[0].h.w, ONE) && !bridge_unload(w[1].h.w, ONE)
        && kept_carry(&w[0], &w[1], -1, t);
    since = ok ? bridge_read_tick(w[0].h.w) : 0;
    ok = ok && give(w[0].h.w, id, count)
        && kept_carry(&w[0], &w[1], since, t);
    for (uint32_t i = 0; i < 2; i++)
        plan_close(&w[i]);
    return (ok || kept_fail(t, "a type with no declarer: %s",
        plan_heard.error));
}
