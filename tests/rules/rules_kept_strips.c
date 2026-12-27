/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** A module unloads, and its type goes from entities that carry a type of
** another module too. The budget has room for the rows of all, but not always
** to join them, or for a husk. Each entity then keeps its other value, and the
** record tells how many rows stay apart or lose only the type:
** docs/extern/bridge_abi.h.md, *When a type goes*.
*/
constexpr uint32_t STRIPS_IDS = 40;
constexpr uint32_t STRIPS_WORLDS = 16;
constexpr uint32_t STRIPS_AGAIN = 20;
constexpr uint32_t STRIPS_TAGS = 4;

static const char FIRST[] = "pa:one@0.1.0";
static const char SECOND[] = "pb:two@0.1.0";
static const char THIRD[] = "pc:three@0.1.0";

typedef struct {
    plan_world_t w;
    uint32_t policy;
    uint32_t words;
    uint32_t both;
    uint32_t alone;
    uint32_t first;
    bool third;
    bool tag;
    uint64_t ids[STRIPS_IDS];
} strips_t;

static void set_tables(host_t *h, void *ud)
{
    const strips_t *s = ud;

    h->cfg.budget.tables = 1 + (s->alone != 0) + 8 * s->tag;
}

/*
** Gives the first entities of a world both types, and the others the first.
** With a third module, each entity also gets the type of it.
*/
static bool fill(strips_t *s)
{
    static uint32_t values[STRIPS_IDS][16];
    bridge_edit_t e[3 * STRIPS_IDS];
    uint32_t n = 0;

    for (uint32_t k = 0; k < s->both + s->alone; k++) {
        values[k][0] = k + 1;
        e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
            s->w.h.w, "pa:A"), s->ids[k], values[k] };
        if (k < s->both)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
                s->w.h.w, "pb:B"), s->ids[k], s->tag ? nullptr : values[k] };
        if (s->third)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
                s->w.h.w, "pc:C"), s->ids[k], values[k] };
    }
    plan_forget();
    return (!bridge_write(s->w.h.w, SECOND, e, n) && !plan_heard.count);
}

static bool load_second(strips_t *s)
{
    static const char *const GRANTS[2] = { "pa:A", "pc:C" };
    const plan_module_t m = { .identity = SECOND, .file = "planned-two",
        .grants = GRANTS, .grant_count = 1 + s->third };
    plan_t p = {};

    plan_add(&p, "f pa:A 0");
    plan_add(&p, "p %u", s->policy);
    if (s->tag)
        plan_add(&p, "t %u 1 0 1 pb:B ", BRIDGE_TAG);
    else
        plan_add(&p, "t 1 1 4 4 pb:B { uint32_t v; }");
    if (s->third)
        plan_add(&p, "f pc:C 0");
    return (!plan_load(&s->w, &p, &m));
}

static bool load_third(strips_t *s)
{
    const plan_module_t m = { .identity = THIRD, .file = "planned-three" };
    plan_t p = {};

    plan_add(&p, "p %u", (uint32_t)BRIDGE_STRIP);
    plan_add(&p, "t 1 1 4 4 pc:C { uint32_t v; }");
    return (!s->third || !plan_load(&s->w, &p, &m));
}

/* A world with that much of columns, or false if it has no room. */
static bool open_with(strips_t *s, uint64_t columns)
{
    const plan_module_t a = { .identity = FIRST, .file = "planned" };
    plan_t p = {};

    s->w = (plan_world_t){ .columns = columns, .set = set_tables,
        .ud = s };
    plan_add(&p, "t %u 1 %u 4 pa:A { uint32_t v[%u]; }", 1
        + 8 * (s->policy == BRIDGE_DELETE), 4 * s->words, s->words);
    if (s->tag)
        plan_add(&p, "t 1 1 4 4 pa:Z { uint32_t v; }");
    if (!plan_open(&s->w) && !plan_load(&s->w, &p, &a) && load_third(s)
        && load_second(s)
        && !bridge_spawn(s->w.h.w, FIRST, s->ids, s->both + s->alone)
        && fill(s))
        return (true);
    plan_close(&s->w);
    return (false);
}

static uint64_t find_least(strips_t *s)
{
    uint64_t low = 0;
    uint64_t high = 1 << 20;
    uint64_t mid;

    while (high - low > 16) {
        mid = low + (high - low) / 2u;
        if (open_with(s, mid)) {
            plan_close(&s->w);
            high = mid;
        } else
            low = mid;
    }
    return (high);
}

/* How many rows of the unload the record tells of, or 0 with no record. */
static uint32_t read_told(const strips_t *s)
{
    uint32_t n = 0;

    if (s->policy == BRIDGE_STRIP)
        (void)sscanf(plan_heard.error, "'pb:B' is stripped, and %u rows stay "
            "in a second table", &n);
    else
        (void)sscanf(plan_heard.error, "'pb:B' is deleted, and %u entities "
            "lose only it", &n);
    return (n);
}

static bool judge(const strips_t *s, uint32_t told, bool tells,
    rules_try_t *t)
{
    const uint32_t type = plan_find_type(s->w.h.w, "pa:A");
    bridge_table_row_t rows[4];
    const int tables = bridge_list_tables(s->w.h.w, rows, 4);
    bridge_budget_t used = {};
    uint32_t v[16];

    for (uint32_t k = 0; k < s->both + s->alone; k++) {
        v[0] = 0;
        (void)bridge_read_value(s->w.h.w, s->ids[k], type,
            (bridge_buffer_t){ v, sizeof(v) });
        if (v[0] != s->first + k + 1)
            return (kept_fail(t, "policy %u: entity %u of %u and %u has the "
                "value %u", s->policy, k, s->both, s->alone, v[0]));
    }
    (void)bridge_usage(s->w.h.w, &used, nullptr);
    if (used.tables != (uint32_t)tables)
        return (kept_fail(t, "%u tables are in use, and the list has %d",
            used.tables, tables));
    if (tells && s->policy == BRIDGE_STRIP && (tables > 1) != (told != 0))
        return (kept_fail(t, "%d tables after a strip, and the record tells "
            "of %u rows", tables, told));
    return (!told || told == s->both || kept_fail(t, "policy %u: the record "
        "tells of %u rows, and %u had the type", s->policy, told, s->both));
}

/*
** The module comes and goes many times. Each time the entities are new, and
** their table, the only one of the world, loses its type.
*/
static bool strip_again(strips_t *s, rules_try_t *t)
{
    bridge_edit_t e[STRIPS_IDS];
    bool ok = true;

    for (uint32_t i = 0; ok && i < STRIPS_AGAIN; i++) {
        for (uint32_t k = 0; k < s->both; k++)
            e[k] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[k],
                nullptr };
        ok = (!bridge_write(s->w.h.w, FIRST, e, s->both) && load_second(s)
            && !bridge_spawn(s->w.h.w, FIRST, s->ids, s->both) && fill(s) && !bridge_unload(s->w.h.w, SECOND))
            || kept_fail(t, "no strip %u: %s", i, plan_heard.error);
        ok = ok && judge(s, read_told(s), true, t);
    }
    return (ok);
}

/*
** The type that goes is a tag, so a table that loses it keeps its length. The
** table of another entity lies after it. What comes later takes no memory of
** the table: each entity keeps its value.
*/
static bool strip_tag(strips_t *s, rules_try_t *t)
{
    const uint32_t zed = plan_find_type(s->w.h.w, "pa:Z");
    const uint32_t value = 0xffff'ffff;
    uint64_t id = 0;
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, zed, 0, &value };
    bool ok = !bridge_spawn(s->w.h.w, FIRST, &id, 1);

    e.id = id;
    ok = ok && !bridge_write(s->w.h.w, FIRST, &e, 1)
        && !bridge_unload(s->w.h.w, SECOND);
    for (uint32_t k = 0; ok && k < s->both; k += 2) {
        e.id = s->ids[k];
        ok = !bridge_write(s->w.h.w, FIRST, &e, 1);
    }
    return ((ok || kept_fail(t, "no strip of a tag: %s", plan_heard.error))
        && judge(s, 0, false, t));
}

/*
** Each entity loses the type of the third module, also those whose rows lie
** in a second table. Then the entities of one of the 2 tables go.
*/
static bool strip_both(strips_t *s, rules_try_t *t)
{
    const uint32_t from = s->words % 2 ? s->both : 0;
    const uint32_t gone = from ? s->alone : s->both;
    bridge_edit_t e[STRIPS_IDS];
    bool ok = !s->third || !bridge_unload(s->w.h.w, THIRD)
        || kept_fail(t, "no unload: %s", plan_heard.error);
    uint32_t count = 0;

    ok = ok && judge(s, 0, false, t);
    for (uint32_t k = 0; k < gone; k++)
        e[count++] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[from
            + k], nullptr };
    ok = ok && (!bridge_write(s->w.h.w, FIRST, e, count) || kept_fail(t,
        "no destroy: %s", plan_heard.error));
    if (!from)
        memmove(s->ids, s->ids + s->both, s->alone * sizeof(*s->ids));
    s->first = from ? 0 : s->both;
    s->both = from ? s->both : s->alone;
    s->alone = 0;
    return (ok && judge(s, 0, false, t));
}

bool rules_strips(rules_try_t *t)
{
    static strips_t s;
    static uint32_t apart;
    static uint32_t bare;
    static uint32_t tags;
    rules_rng_t r = { t->seed ^ 0xcbbb9d5dc1059ed8ull };
    uint32_t told;
    bool ok = true;

    for (uint32_t i = 0; ok && i < STRIPS_WORLDS; i++) {
        s = (strips_t){ .policy = i % 2 ? BRIDGE_DELETE : BRIDGE_STRIP,
            .words = 1 + rules_below(&r, 16), .both = 1 + rules_below(&r,
            STRIPS_IDS / 2) };
        s.alone = i % 4 < 2 ? 0 : 1 + rules_below(&r, STRIPS_IDS / 2);
        s.third = i % 8 == 6;
        if (!open_with(&s, i % 4 ? find_least(&s) + 8 * rules_below(&r, 64)
            : 1 << 16))
            continue;
        plan_forget();
        ok = !bridge_unload(s.w.h.w, SECOND) || kept_fail(t, "no unload: %s",
            plan_heard.error);
        told = read_told(&s);
        apart += s.policy == BRIDGE_STRIP && told;
        bare += s.policy == BRIDGE_DELETE && told;
        ok = ok && judge(&s, told, true, t) && (i % 4 || strip_again(&s, t))
            && (i % 4 != 2 || strip_both(&s, t));
        plan_close(&s.w);
    }
    for (uint32_t i = 0; ok && i < STRIPS_TAGS; i++) {
        s = (strips_t){ .policy = BRIDGE_STRIP, .tag = true,
            .words = 1 + rules_below(&r, 16),
            .both = 1 + rules_below(&r, STRIPS_IDS) };
        ok = (open_with(&s, 1 << 16) || kept_fail(t, "no world of a tag: %s",
            plan_heard.error)) && strip_tag(&s, t);
        plan_close(&s.w);
        tags++;
    }
    rules_need("a strip of a tag", tags);
    rules_need("a strip with no room to join the rows", apart);
    rules_need("a delete with no room for the husks", bare);
    return (ok);
}
