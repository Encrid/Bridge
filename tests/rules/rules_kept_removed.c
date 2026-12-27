/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "played.h"
#include "rules_kept.h"

/*
** An observer has a term on pa:T0 and one on pa:T1, which an entity can lack.
** Each write destroys 1 to 3 entities. The record of each one has the bit of
** pa:T1 only if that entity had it, and not one that left before it:
** docs/extern/bridge_abi.h.md, *Removed values*.
*/
constexpr uint32_t REMOVED_ENTITIES = 9;
constexpr uint32_t REMOVED_MOST = 3;

static const char GOES[] = "pa:one@0.1.0";
static const char HEARS[] = "pb:two@0.1.0";
static const char *const NAMES[2] = { "pa:T0", "pa:T1" };

typedef struct {
    plan_world_t w;
    uint64_t ids[REMOVED_ENTITIES];
    uint32_t values[REMOVED_ENTITIES][2];
    bool both[REMOVED_ENTITIES];
} removed_t;

static bool load_both(removed_t *s)
{
    const plan_module_t goes = { .identity = GOES, .file = "planned" };
    const plan_module_t hears = { .identity = HEARS, .file = "planned-two",
        .grants = NAMES, .grant_count = 2 };
    plan_t p = {};
    plan_t q = {};

    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "t 1 1 4 4 pa:T1 { uint32_t v; }");
    plan_add(&p, "s update 0.1.1 - -");
    plan_add(&q, "f pa:T0 4");
    plan_add(&q, "f pa:T1 4");
    plan_add(&q, "o %u 0.1.1,1.1.%u - - -", (uint32_t)BRIDGE_ON_LEAVE,
        (uint32_t)BRIDGE_OPTIONAL);
    return (!plan_open(&s->w) && !plan_load(&s->w, &p, &goes)
        && !plan_load(&s->w, &q, &hears));
}

static bool fill(removed_t *s, rules_rng_t *r)
{
    bridge_edit_t e[2 * REMOVED_ENTITIES];
    uint32_t n = 0;

    if (bridge_spawn(s->w.h.w, GOES, s->ids, REMOVED_ENTITIES))
        return (false);
    for (uint32_t i = 0; i < REMOVED_ENTITIES; i++) {
        s->both[i] = rules_below(r, 2);
        for (uint32_t k = 0; k <= s->both[i]; k++) {
            s->values[i][k] = 1 + rules_below(r, 1000);
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
                s->w.h.w, NAMES[k]), s->ids[i], &s->values[i][k] };
        }
    }
    return (!bridge_write(s->w.h.w, GOES, e, n));
}

/* The records of the entities from a place on, in the order of the list. */
static bool judge(const removed_t *s, uint32_t from, uint32_t count,
    rules_try_t *t)
{
    const plan_record_t *k;
    uint32_t n = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        k = &plan_heard.r[i];
        if (strcmp(k->text, "removed a"))
            continue;
        if (n == count || k->arg[0] != (s->both[from + n] ? 3 : 1)
            || k->arg[1] != s->values[from + n][0])
            return (kept_fail(t, "entity %u leaves with mask %u and value %u",
                from + n, k->arg[0], k->arg[1]));
        n++;
    }
    return (n == count || kept_fail(t, "%u of %u leaves are heard", n,
        count));
}

/*
** A write that is refused after a good edit leaves the room for changes that
** the module had. The module checks that in the next phase. A second refusal
** gives its own reason.
*/
static bool try_refused(removed_t *s, rules_try_t *t)
{
    const uint32_t type = plan_find_type(s->w.h.w, NAMES[0]);
    const bridge_edit_t e[2] = { { BRIDGE_EDIT_ATTACH, type, s->ids[0],
        &s->values[0][0] }, { BRIDGE_EDIT_DESTROY, 0, 0, nullptr } };
    const bridge_edit_t other = { BRIDGE_EDIT_DETACH, 9999, s->ids[0],
        nullptr };

    if (bridge_write(s->w.h.w, GOES, e, 2) != 1)
        return (kept_fail(t, "a destroy of the id 0 is taken"));
    plan_forget();
    if (bridge_write(s->w.h.w, GOES, &other, 1) != 1 || strcmp(
        plan_heard.error, "module 'pa:one@0.1.0' writes nothing: it names "
        "type 9999, which it did not declare"))
        return (kept_fail(t, "a detach of no type says \"%s\"",
            plan_heard.error));
    return (!bridge_run_phase(s->w.h.w, "update") || kept_fail(t, "no phase "
        "after a refused write: %s", plan_heard.error));
}

/*
** The host attaches pa:T0 as a third module. The observer of a second one then
** destroys the entity, before the one of the third gives it pa:T1. So that
** change does nothing, but it is not of the list: the write says that each of
** its edits applied. See docs/extern/bridge.h.md, *bridge_write*.
*/
static bool try_later(rules_try_t *t)
{
    static const char THIRD[] = "pc:three@0.1.0";
    const plan_module_t m[3] = { { .identity = GOES, .file = "planned" },
        { .identity = HEARS, .file = "planned-two", .grants = NAMES,
        .grant_count = 2 }, { .identity = THIRD, .file = "planned-three",
        .grants = NAMES, .grant_count = 2 } };
    static const uint32_t zero;
    plan_world_t w = { .passes = 2 };
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &zero };
    plan_t p[3] = {};
    int got = -1;
    bool dead = false;

    for (uint32_t i = 0; i < 2; i++) {
        plan_add(&p[0], "t 1 1 4 4 %s { uint32_t v; }", NAMES[i]);
        plan_add(&p[1], "f %s 4", NAMES[i]);
        plan_add(&p[2], "f %s 4", NAMES[i]);
    }
    plan_add(&p[2], "o 1 0.1.1 - 1 1");
    if (!plan_open(&w) && !plan_load(&w, &p[0], &m[0])
        && !bridge_spawn(w.h.w, GOES, &e.id, 1)) {
        plan_add(&p[1], "i %u,%u", (uint32_t)(e.id >> 32), (uint32_t)e.id);
        plan_add(&p[1], "o 1 0.1.1 - - -");
        plan_add(&p[1], "c 2 1 %u,1,0,0", (uint32_t)PLAYED_DESTROY);
        e.type = plan_find_type(w.h.w, NAMES[0]);
        if (!plan_load(&w, &p[1], &m[1]) && !plan_load(&w, &p[2], &m[2]))
            got = bridge_write(w.h.w, THIRD, &e, 1);
        dead = bridge_read_value(w.h.w, e.id, e.type, (bridge_buffer_t){})
            == BRIDGE_READ_DEAD;
    }
    plan_close(&w);
    return ((!got && dead) || kept_fail(t, "a write whose observer changes a "
        "dead entity gives %d, and the entity %s: %s", got, dead ? "is dead"
        : "lives", plan_heard.error));
}

bool rules_kept_removed(rules_rng_t *r, rules_try_t *t)
{
    static removed_t s;
    bridge_edit_t e[REMOVED_MOST];
    uint32_t count;
    bool ok;

    s = (removed_t){};
    ok = (load_both(&s) && fill(&s, r)) || kept_fail(t, "no world: %s",
        plan_heard.error);
    ok = ok && try_refused(&s, t);
    for (uint32_t i = 0; ok && i < REMOVED_ENTITIES; i += count) {
        count = 1 + rules_below(r, REMOVED_MOST);
        count = count < REMOVED_ENTITIES - i ? count : REMOVED_ENTITIES - i;
        for (uint32_t n = 0; n < count; n++)
            e[n] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s.ids[i + n],
                nullptr };
        plan_forget();
        ok = !bridge_write(s.w.h.w, GOES, e, count)
            || kept_fail(t, "no destroy: %s", plan_heard.error);
        ok = ok && judge(&s, i, count, t);
    }
    plan_close(&s.w);
    return (ok && try_later(t));
}
