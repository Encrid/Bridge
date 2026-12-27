/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "played.h"
#include "rules_kept.h"

static const char OWNER[] = "pa:one@0.1.0";
static const char *const FOREIGN[3] = { "pa:Keep", "pa:Skip", "pa:Copied" };

static bool load(plan_world_t *w, uint32_t count)
{
    const bridge_setting_t given = { "count", BRIDGE_INT, {}, { .i = count } };
    bridge_artifact_t a;

    host_state_plain(&a, "cloner:cloner@0.1.0", nullptr);
    host_name_module(&a, "cloner");
    a.cfg.spawns = 64;
    a.cfg.settings = &given;
    a.cfg.setting_count = 1;
    return (!bridge_load(w->h.w, &a));
}

/* Entity i of the sources holds i + 1, and so does the copy i. */
static bool judge(plan_world_t *w, uint32_t count, uint32_t run,
    rules_try_t *t)
{
    const uint32_t type = plan_find_type(w->h.w, "cloner:Num");
    const plan_record_t *k = plan_heard.r;
    uint32_t value;
    uint32_t said = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (strcmp(k[i].text, "clone"))
            continue;
        said++;
        value = 0;
        if (bridge_read_value(w->h.w, KEPT_FIRST | k[i].arg[1], type,
            (bridge_buffer_t){ &value, sizeof(value) }) != 1
            || value != k[i].arg[0] + 1)
            return (kept_fail(t, "%u sources, the new ids at %d ids after "
                "them: copy %u holds %u", count, (int)run - (int)count,
                k[i].arg[0], value));
    }
    return (said == count || kept_fail(t, "%u sources gave %u new ids: %s",
        count, said, plan_heard.error));
}

/* The owner makes an entity that has the types of the bits of has. */
static bool give_types(plan_world_t *w, uint32_t has, uint64_t *id)
{
    const plan_module_t m = { .identity = OWNER, .file = "planned" };
    const uint32_t value = 7;
    bridge_edit_t e[3];
    uint32_t n = 0;
    plan_t p = {};

    for (uint32_t k = 0; k < 3; k++)
        plan_add(&p, "t %u 1 4 4 %s { uint32_t v; }", k ? k == 1 ? 17 : 1
            : 9, FOREIGN[k]);
    if (plan_load(w, &p, &m) || bridge_spawn(w->h.w, OWNER, id, 1))
        return (false);
    for (uint32_t k = 0; k < 3; k++)
        if (has >> k & 1)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
                w->h.w, FOREIGN[k]), *id, &value };
    return (!n || !bridge_write(w->h.w, OWNER, e, n));
}

/*
** The init of a module with no grant clones an entity that has types of
** another module. Only a type that the clone would copy needs a grant.
*/
static bool clone_foreign(uint32_t has, rules_try_t *t)
{
    static plan_world_t w;
    const plan_module_t m = { .identity = "pb:two@0.1.0",
        .file = "planned-two" };
    const bool copied = has >> 2 & 1;
    uint64_t id = 0;
    plan_t p = {};
    bool ok;
    int got;

    w = (plan_world_t){};
    ok = (!plan_open(&w) && give_types(&w, has, &id)) || kept_fail(t,
        "no entity to clone: %s", plan_heard.error);
    plan_add(&p, "i %u,%u", (uint32_t)(id >> 32), (uint32_t)id);
    plan_add(&p, "c 6 1 %u,1,1,0", (uint32_t)PLAYED_CLONE);
    plan_forget();
    got = ok ? plan_load(&w, &p, &m) : 0;
    ok = ok && ((got != 0) == copied || kept_fail(t, "a clone of the types "
        "%u of another module gives %d: %s", has, got, plan_heard.error));
    ok = ok && (!copied || plan_said("clone: it copies 'pa:Copied', which it "
        "may not write: no grant says so") || kept_fail(t, "a clone with no "
        "grant says: %s", plan_heard.error));
    plan_close(&w);
    return (ok);
}

/*
** Each new entity of a clone copies the entity at its own place in the list
** of the sources, wherever the list of the new ids is in the scratch arena:
** docs/extern/bridge_abi.h.md, *clone*.
*/
bool rules_clone(rules_try_t *t)
{
    static plan_world_t w;
    rules_rng_t r = { t->seed ^ 0xd6e8feb86659fd93ull };
    const uint32_t count = 2 + rules_below(&r, 15);
    bool ok;

    w = (plan_world_t){};
    ok = (!plan_open(&w) && load(&w, count)) || kept_fail(t, "no world: %s",
        plan_heard.error);
    for (uint32_t run = 0; ok && run <= 2 * count; run++) {
        plan_forget();
        ok = (!bridge_run_phase(w.h.w, "update") && judge(&w, count, run, t))
            || kept_fail(t, "the phase failed: %s", plan_heard.error);
    }
    for (uint32_t has = 0; ok && has < 8; has++)
        ok = clone_foreign(has, t);
    plan_close(&w);
    ok = ok && rules_kept_chained(&r, t);
    return (ok);
}
