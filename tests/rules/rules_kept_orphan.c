/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** A finder can attach a type after its declarer unloaded. Its on_destroy and
** its on_clone go with the declarer: docs/intern/storage/storage_husk.c.md.
** So the destroy of a carrier leaves a husk only while the declarer is there.
** Another module can declare the type too, and then all stays as it was. The
** unload of the last declarer strips the husk, which has nothing left then and
** goes.
*/
static const char *const ID[3] = { "pa:one@0.1.0", "pb:two@0.1.0",
    "pa:six@0.1.0" };
static const char *const FILES[3] = { "planned", "planned-two",
    "planned-three" };
static const char *const TYPE[1] = { "pa:T" };

/* The ids that the finder holds are entities in use, and nothing else is. */
constexpr uint32_t ORPHAN_SPAWNS = 32;

static bool open_world(plan_world_t *w, bool twice, rules_try_t *t)
{
    bool ok = !plan_open(w);

    for (uint32_t i = 0; ok && i < 2u + twice; i++) {
        const plan_module_t m = { .identity = ID[i], .file = FILES[i],
            .grants = TYPE, .grant_count = i == 1,
            .spawns = ORPHAN_SPAWNS };
        plan_t p = {};

        if (i == 1)
            plan_add(&p, "f pa:T 4");
        else
            plan_add(&p, "d %u %u %u %u %u 4 4 0 pa:T { uint32_t v; }",
                BRIDGE_STRUCT, BRIDGE_STRIP, BRIDGE_TABLE,
                BRIDGE_ON_DESTROY_KEEP, BRIDGE_ON_CLONE_SKIP);
        ok = !plan_load(w, &p, &m);
    }
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

static bool strip(plan_world_t *w, bool gone, bool twice, rules_try_t *t)
{
    bridge_budget_t used = {};
    const bool ok = (gone || !bridge_unload(w->h.w, ID[0]))
        && (!twice || !bridge_unload(w->h.w, ID[2]))
        && !bridge_usage(w->h.w, &used, nullptr) && used.entities == ORPHAN_SPAWNS;

    return (ok || kept_fail(t, "%llu entities stay after the last declarer: "
        "%s", (unsigned long long)used.entities, plan_heard.error));
}

bool rules_kept_orphan(uint32_t draw, rules_try_t *t)
{
    static const uint32_t value = 7;
    const bool gone = draw % 2;
    const bool twice = draw / 2 % 2;
    const bool husk = !gone || twice;
    uint32_t got = 0;
    plan_world_t w = {};
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &value };
    bool ok = open_world(&w, twice, t) && (!gone || !bridge_unload(w.h.w,
        ID[0]) || kept_fail(t, "no unload: %s", plan_heard.error));

    if (ok) {
        e.type = plan_find_type(w.h.w, TYPE[0]);
        ok = !bridge_spawn(w.h.w, ID[1], &e.id, 1)
            && !bridge_write(w.h.w, ID[1], &e, 1);
        e = (bridge_edit_t){ .kind = BRIDGE_EDIT_DESTROY, .id = e.id,
            .type = e.type };
        ok = (ok && !bridge_write(w.h.w, ID[1], &e, 1)) || kept_fail(t,
            "no carrier: %s", plan_heard.error);
    }
    if (ok)
        (void)bridge_read_value(w.h.w, e.id, e.type, (bridge_buffer_t){
            &got, sizeof(got) });
    ok = ok && (got == (husk ? value : 0) || kept_fail(t, "a type of %u "
        "declarers leaves %u on a destroyed carrier", 1 + twice - gone, got))
        && strip(&w, gone, twice, t);
    plan_close(&w);
    return (ok);
}
