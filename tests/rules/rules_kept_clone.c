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

constexpr uint32_t NAMING = 7;

/* What a copy must name: the copy of a source, or the same entity. */
static uint64_t map_name(uint64_t name, uint32_t first, uint32_t count,
    const uint64_t *copy)
{
    const uint32_t i = (uint32_t)name - 1 - first;

    return (name && i < count ? copy[i] : name);
}

/*
** An actor clones a row of entities that name each other. A field of a copy
** that names a source names the copy of it, whatever the kind of the field is,
** and each other name stays: docs/extern/bridge_abi.h.md, *clone*.
*/
static bool clone_names(rules_rng_t *r, rules_try_t *t)
{
    static plan_world_t w;
    const plan_module_t m = { .identity = OWNER, .file = "planned",
        .spawns = 2 * NAMING };
    const uint32_t count = 1 + rules_below(r, NAMING - 1);
    const uint32_t first = rules_below(r, NAMING - count);
    uint64_t value[NAMING][3];
    uint64_t copy[NAMING] = {};
    uint64_t ids[NAMING];
    uint32_t made = 0;
    plan_t p = {};
    bool ok;

    w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 %u 24 8 pa:Names { bridge_ref_clear_t a; "
        "bridge_ref_cascade_t b; bridge_ref_keep_t c; }",
        rules_below(r, 2) ? BRIDGE_TABLE : BRIDGE_SPARSE_SET);
    plan_add(&p, "a %u 0", (uint32_t)BRIDGE_RUN_SHARED);
    plan_add(&p, "i 1,1,1,2,1,3,1,4,1,5,1,6,1,7");
    plan_add(&p, "c 0 1 %u,%u,%u,0", (uint32_t)PLAYED_CLONE, 1 + first,
        count);
    ok = !plan_open(&w) && !plan_load(&w, &p, &m)
        && !bridge_spawn(w.h.w, OWNER, ids, NAMING)
        && ids[NAMING - 1] == (KEPT_FIRST | NAMING);
    for (uint32_t i = 0; ok && i < NAMING; i++) {
        const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(w.h.w,
            "pa:Names"), ids[i], value[i] };

        for (uint32_t k = 0; k < 3; k++)
            value[i][k] = rules_below(r, 5) ? ids[rules_below(r, NAMING)] : 0;
        ok = !bridge_write(w.h.w, OWNER, &e, 1);
    }
    plan_forget();
    ok = (ok && !bridge_run_phase(w.h.w, "update")) || kept_fail(t,
        "no clone of names: %s", plan_heard.error);
    for (uint32_t i = 0; i < plan_heard.count && made < count; i++)
        if (!strcmp(plan_heard.r[i].text, "made"))
            copy[made++] = (uint64_t)plan_heard.r[i].arg[0] << 32
                | plan_heard.r[i].arg[1];
    for (uint32_t i = 0; ok && i < 3 * count; i++) {
        const uint64_t was = value[first + i / 3][i % 3];
        const uint64_t want = map_name(was, first, count, copy);
        uint64_t is[3] = {};

        ok = (made == count && bridge_read_value(w.h.w, copy[i / 3],
            plan_find_type(w.h.w, "pa:Names"), (bridge_buffer_t){ is,
            sizeof(is) }) == 1 && is[i % 3] == want) || kept_fail(t, "field "
            "%u of copy %u names %llx, and not %llx", i % 3, i / 3,
            (unsigned long long)is[i % 3], (unsigned long long)want);
    }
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
    for (uint32_t i = 0; ok && i < 4; i++)
        ok = clone_names(&r, t);
    ok = ok && rules_kept_chained(&r, t);
    return (ok);
}
