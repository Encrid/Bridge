/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include <string.h>

#include "rules_kept.h"

/*
** A module that finds types in a phase needs more of its spans at the next
** barrier. With as many bytes as that barrier writes, each run goes on. With 8
** bytes less, or with only those of its load, Bridge stops the module with the
** text of the spans, and the other module runs: docs/extern/bridge.h.md, *The
** private memory*. What the finds need can be more than 1 page of the system,
** so a write past the spans ends the program. A module that reads 1 table more
** at each barrier has room for its spans one after the other, and not for the
** places that they left.
*/
constexpr uint32_t TIGHT_TYPES = 9;
constexpr uint32_t TIGHT_WORLDS = 3;
constexpr uint32_t TIGHT_PAGE = 1 << 16;
constexpr uint32_t TIGHT_SETS = 8;
constexpr uint32_t TIGHT_READERS = 4;

static const char FIRST[] = "pa:one@0.1.0";
static const char SECOND[] = "pb:two@0.1.0";
static const char *const GRANTS[TIGHT_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3", "pa:T4", "pa:T5", "pa:T6", "pa:T7", "pa:T8" };

typedef struct {
    plan_world_t w;
    uint32_t tables;
    uint32_t types;
    uint32_t own;
    uint32_t systems;
    enum bridge_storage storage[TIGHT_TYPES];
    int64_t spans;
    uint32_t loaded;
    uint32_t most;
} tight_t;

static void set_tables(host_t *h, void *ud)
{
    const tight_t *s = ud;

    h->cfg.budget.tables = s->tables;
    h->cfg.budget.types = 2 * TIGHT_TYPES + 2 + (plan_room.far
        ? PLAN_FILLS : 0);
    h->cfg.budget.messages = 4096;
    h->cfg.budget.sparse_sets = TIGHT_TYPES;
    h->cfg.budget.direct_indexed = TIGHT_TYPES;
}

static void set_spans(bridge_module_config_t *cfg, void *ud)
{
    const tight_t *s = ud;

    cfg->spans = s->spans;
}

static void set_wide(bridge_module_config_t *cfg, [[maybe_unused]] void *ud)
{
    cfg->spans = 1 << 24;
}

static uint32_t get_peak(const tight_t *s)
{
    bridge_module_usage_row_t rows[2] = {};

    (void)bridge_module_usage(s->w.h.w, rows, 2);
    return (rows[1].spans_peak);
}

static bool load_both(tight_t *s)
{
    const plan_module_t a = { .identity = FIRST, .file = "planned",
        .state = set_wide };
    const plan_module_t b = { .identity = SECOND, .file = "planned-two",
        .reads = GRANTS, .read_count = TIGHT_TYPES, .state = set_spans,
        .ud = s };
    plan_t p = {};

    for (uint32_t k = 0; k < TIGHT_TYPES; k++)
        plan_add(&p, "t 1 %u 4 4 %s { uint32_t v; }", s->storage[k],
            GRANTS[k]);
    plan_add(&p, "s update - - -");
    if (plan_load(&s->w, &p, &a))
        return (false);
    p = (plan_t){};
    for (uint32_t k = 0; k < s->own; k++)
        plan_add(&p, "t 1 1 4 4 pb:O%u { uint32_t v; }", k);
    plan_add(&p, "g %u pa:T", s->types);
    for (uint32_t k = 0; k < s->systems; k++)
        plan_add(&p, "s update - - -");
    return (!plan_load(&s->w, &p, &b));
}

/* Runs a world with so many bytes of spans. With stops, they are too few. */
static bool run(tight_t *s, int64_t spans, bool stops, rules_try_t *t)
{
    char want[PLAN_LINE];
    uint32_t runs = 0;
    bool ok;

    s->spans = spans;
    s->w = (plan_world_t){ .wide = true, .set = set_tables, .ud = s };
    (void)snprintf(want, sizeof(want), "module '%s' is stopped: what its "
        "queries match no longer fits in its spans of %lld bytes", SECOND,
        (long long)spans);
    ok = !plan_open(&s->w) && load_both(s);
    if (!ok)
        (void)kept_fail(t, "no load with spans of %lld bytes: %s",
            (long long)spans, plan_heard.error);
    s->loaded = ok ? get_peak(s) : 0;
    while (ok && runs < 3) {
        ok = !bridge_run_phase(s->w.h.w, "update");
        runs++;
    }
    s->most = ok ? get_peak(s) : 0;
    if (ok && (plan_said(want) != stops || plan_count_said("ran", FIRST)
        != runs || plan_count_said("found", SECOND) != (stops ? 1 : runs)))
        ok = kept_fail(t, "%u types of %u tables in spans of %lld bytes: "
            "the module %s, and the text is \"%s\"", s->types, s->tables,
            (long long)spans, stops ? "must stop" : "must run",
            plan_heard.error);
    plan_close(&s->w);
    return (ok);
}

static bool try_world(tight_t *s, rules_rng_t *r, rules_try_t *t)
{
    static uint32_t far;
    const int64_t cell = 4 * ((int64_t)s->tables + TIGHT_TYPES + 1);
    int64_t loaded;
    int64_t most;

    if (!run(s, 1 << 24, false, t))
        return (false);
    loaded = (s->loaded + 7ll) & ~7ll;
    most = (s->most + 7ll) & ~7ll;
    if (most - loaded < s->types * cell)
        return (kept_fail(t, "%u types more need %lld bytes, and each has "
            "%lld bytes of cells", s->types, (long long)(most - loaded),
            (long long)cell));
    far += most - loaded > TIGHT_PAGE;
    rules_need("types that need more than a page", far);
    return (run(s, most, false, t) && run(s, most - 8, true, t)
        && run(s, loaded, true, t) && run(s, loaded + 8
            * (int64_t)rules_below(r, (uint32_t)(most - loaded) / 8), true,
            t));
}

/* A new entity has pa:T0, and the types of the bits of k. */
static bool add_table(const tight_t *s, uint32_t k)
{
    static const uint32_t value = 1;
    bridge_edit_t e[4];
    uint64_t id;
    uint32_t n = 0;

    if (bridge_spawn(s->w.h.w, FIRST, &id, 1))
        return (false);
    for (uint32_t i = 0; i < 4; i++)
        if (!i || k >> (i - 1) & 1)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
                s->w.h.w, GRANTS[i]), id, &value };
    return (!bridge_write(s->w.h.w, FIRST, e, n));
}

static bool load_readers(tight_t *s)
{
    const plan_module_t a = { .identity = FIRST, .file = "planned" };
    const plan_module_t b = { .identity = SECOND, .file = "planned-two",
        .reads = GRANTS, .read_count = 1, .state = set_spans, .ud = s };
    plan_t p = {};

    for (uint32_t k = 0; k < 4; k++)
        plan_add(&p, "t 1 1 4 4 %s { uint32_t v; }", GRANTS[k]);
    if (plan_load(&s->w, &p, &a))
        return (false);
    for (uint32_t k = 0; k < s->own; k++)
        if (!add_table(s, k))
            return (false);
    p = (plan_t){};
    plan_add(&p, "f %s 4", GRANTS[0]);
    for (uint32_t k = 0; k < TIGHT_READERS; k++)
        plan_add(&p, "s update 0.1.1 - -");
    return (!plan_load(&s->w, &p, &b));
}

/* Each reader walks count tables of 1 row. */
static bool judge_readers(const tight_t *s, uint32_t count, rules_try_t *t)
{
    uint32_t right = 0;

    plan_forget();
    if (bridge_run_phase(s->w.h.w, "update"))
        return (kept_fail(t, "no phase: %s", plan_heard.error));
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        right += !strcmp(plan_heard.r[i].text, "ran")
            && plan_heard.r[i].arg[0] == count
            && plan_heard.r[i].arg[1] == count;
    return (right == TIGHT_READERS || kept_fail(t, "%u of %u systems walk %u "
        "tables in spans of %lld bytes: %s", right, TIGHT_READERS, count,
        (long long)s->spans, plan_heard.error));
}

/* A world where own tables come before the module, and the others after it. */
static bool run_readers(tight_t *s, uint32_t own, int64_t spans,
    rules_try_t *t)
{
    bool ok;

    s->own = own;
    s->spans = spans;
    s->tables = 2 * TIGHT_SETS;
    s->w = (plan_world_t){ .wide = true, .set = set_tables, .ud = s };
    ok = (!plan_open(&s->w) && load_readers(s)) || kept_fail(t,
        "no readers: %s", plan_heard.error);
    for (uint32_t k = own; ok && k < TIGHT_SETS; k++)
        ok = (add_table(s, k) || kept_fail(t, "no table: %s",
            plan_heard.error)) && judge_readers(s, k + 1, t);
    s->most = ok ? get_peak(s) : 0;
    plan_close(&s->w);
    return (ok);
}

bool rules_tight(rules_try_t *t)
{
    static tight_t s;
    rules_rng_t r = { t->seed ^ 0x3c6ef372fe94f82bull };
    bool ok = true;

    plan_room.leaves = true;
    for (uint32_t i = 0; ok && i < TIGHT_WORLDS; i++) {
        s.tables = 1 + rules_below(&r, i ? 256 : 20'000);
        s.types = i ? 1 + rules_below(&r, TIGHT_TYPES) : TIGHT_TYPES;
        s.own = rules_below(&r, 4);
        s.systems = 1 + rules_below(&r, 4);
        for (uint32_t k = 0; k < TIGHT_TYPES; k++)
            s.storage[k] = 1 + rules_below(&r, BRIDGE_MESSAGE);
        ok = try_world(&s, &r, t);
    }
    return (ok && run_readers(&s, TIGHT_SETS, 1 << 16, t)
        && run_readers(&s, rules_below(&r, TIGHT_SETS), (s.most + 7ll)
        & ~7ll, t));
}
