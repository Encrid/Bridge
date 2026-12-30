/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include <string.h>

#include "rules_kept.h"

/*
** A module that finds types in a phase needs more of its spans at the next
** barrier. With as many bytes as that barrier writes, each run goes on. With 8
** bytes less, or with only those of its load, a find is refused with the text of
** the spans, and the other module runs: docs/extern/bridge.h.md, *The private
** memory*. What the finds need can be more than 1 page of the system, so a write
** past the spans ends the program. After such a find, the columns of the module
** move, and its shutdown gives each value. A module that reads 1 table more
** at each barrier has room for its spans one after the other, and not for the
** places that they left.
*/
constexpr uint32_t TIGHT_TYPES = 9;
constexpr uint32_t TIGHT_WORLDS = 3;
constexpr uint32_t TIGHT_PAGE = 1 << 16;
constexpr uint32_t TIGHT_SETS = 8;
constexpr uint32_t TIGHT_READERS = 4;
constexpr uint32_t TIGHT_ROWS = 40;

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
    uint32_t pad;
} tight_t;

static void set_tables(host_t *h, void *ud)
{
    const tight_t *s = ud;

    h->cfg.budget.tables = s->tables;
    h->cfg.budget.types = 2 * TIGHT_TYPES + 2 + (plan_room.far
        ? PLAN_FILLS : 0);
    h->cfg.budget.messages = 4096;
    h->cfg.budget.references = 1024;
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

static uint32_t get_first_peak(const tight_t *s)
{
    bridge_module_usage_row_t row = {};

    (void)bridge_module_usage(s->w.h.w, &row, 1);
    return (row.spans_peak);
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
    (void)snprintf(want, sizeof(want), "system 'sa' failed: its spans of %lld "
        "bytes do not hold a column_base of", (long long)spans);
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
        != runs || plan_count_said("found", SECOND) != runs))
        ok = kept_fail(t, "%u types of %u tables in spans of %lld bytes: "
            "a find %s, and the text is \"%s\"", s->types, s->tables,
            (long long)spans, stops ? "must fail" : "must give a slot",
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

/* The first module makes count rows of its first type. Row i has i. */
static bool add_rows(const tight_t *s, uint32_t from, uint32_t count)
{
    bridge_edit_t e[TIGHT_ROWS];
    uint32_t value[TIGHT_ROWS];
    uint64_t ids[TIGHT_ROWS];

    if (bridge_spawn(s->w.h.w, FIRST, ids, count))
        return (false);
    for (uint32_t i = 0; i < count; i++) {
        value[i] = from + i;
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w,
            GRANTS[0]), ids[i], &value[i] };
    }
    return (!bridge_write(s->w.h.w, FIRST, e, count));
}

static bool load_late(tight_t *s)
{
    const plan_module_t a = { .identity = FIRST, .file = "planned" };
    const plan_module_t b = { .identity = SECOND, .file = "planned-two",
        .reads = GRANTS, .read_count = TIGHT_TYPES, .state = set_spans,
        .ud = s };
    plan_t p = {};

    for (uint32_t k = 0; k < TIGHT_TYPES; k++)
        plan_add(&p, "t 1 1 4 4 %s { uint32_t v; }", GRANTS[k]);
    if (plan_load(&s->w, &p, &a))
        return (false);
    p = (plan_t){};
    plan_add(&p, "f %s 4", GRANTS[0]);
    plan_add(&p, "g %u pa:T", s->types);
    plan_add(&p, "s update 0.1.1 - -");
    plan_add(&p, "l 9");
    return (!plan_load(&s->w, &p, &b));
}

/*
** The second module finds the types with 1 row in the column that it reads. Then
** the first module makes the others, so the column moves. The shutdown of the
** second one reads each value, also if a find or the query had no room.
*/
static bool run_late(tight_t *s, int64_t spans, bool stops, rules_try_t *t)
{
    const uint32_t sum = TIGHT_ROWS * (TIGHT_ROWS + 1) / 2;
    bool ok;

    s->spans = spans;
    s->w = (plan_world_t){ .wide = true, .set = set_tables, .ud = s };
    ok = !plan_open(&s->w) && load_late(s) && add_rows(s, 1, 1);
    s->loaded = ok ? get_peak(s) : 0;
    plan_forget();
    ok = ok && !bridge_run_phase(s->w.h.w, "update")
        && (plan_said("do not hold a column_base")
        || plan_said("no longer fits in its spans")) == stops;
    s->most = ok ? get_peak(s) : 0;
    ok = ok && add_rows(s, 2, TIGHT_ROWS - 1);
    plan_forget();
    plan_close(&s->w);
    for (uint32_t i = 0; ok && i < plan_heard.count && i < PLAN_HEARD; i++)
        if (!strcmp(plan_heard.r[i].text, "worth"))
            return (plan_heard.r[i].arg[0] == TIGHT_ROWS
                && plan_heard.r[i].arg[1] == sum ? true : kept_fail(t, "with "
                "spans of %lld bytes, a shutdown finds %u rows and the sum "
                "%u", (long long)spans, plan_heard.r[i].arg[0],
                plan_heard.r[i].arg[1]));
    return (kept_fail(t, "no shutdown with spans of %lld bytes: %s",
        (long long)spans, plan_heard.error));
}

static bool try_late(tight_t *s, rules_rng_t *r, rules_try_t *t)
{
    s->tables = 1 + rules_below(r, 256);
    s->types = 2 + rules_below(r, TIGHT_TYPES - 1);
    if (!run_late(s, 1 << 20, false, t))
        return (false);
    return (run_late(s, ((s->loaded + 7ll) & ~7ll) + 8
        * (int64_t)rules_below(r, (s->most - s->loaded) / 8), true, t));
}

/* A world with so many bytes of spans, before or after its finds. */
static bool open_found(tight_t *s, int64_t spans, bool finds)
{
    s->spans = spans;
    s->w = (plan_world_t){ .wide = true, .set = set_tables, .ud = s };
    return (!plan_open(&s->w) && load_both(s) && (!finds
        || !bridge_run_phase(s->w.h.w, "update")));
}

static uint64_t get_checksum(bridge_world_t *w)
{
    uint64_t sum = 0;

    (void)bridge_checksum(w, &sum);
    return (sum);
}

/*
** An image gives a module the types that it found there. A world whose spans have
** no room for them refuses it, and stays as it was. One with that room takes it.
*/
static bool try_found(tight_t *s, rules_rng_t *r, rules_try_t *t)
{
    bool ok = open_found(s, 1 << 24, true);
    const int64_t most = ok ? (get_peak(s) + 7ll) & ~7ll : 0;
    const rules_bytes_t image = ok ? rules_take(s->w.h.w, -1)
        : (rules_bytes_t){};
    uint64_t was;

    plan_close(&s->w);
    ok = ok && open_found(s, most - 8 * (int64_t)(1 + rules_below(r,
        s->tables / 2 + 1)), false);
    was = ok ? get_checksum(s->w.h.w) : 0;
    ok = ok && bridge_apply_image(s->w.h.w, image.at, image.len)
        && plan_said("a module found types that its spans have no room for "
        "here") && get_checksum(s->w.h.w) == was;
    plan_close(&s->w);
    ok = ok && open_found(s, most, false)
        && !bridge_apply_image(s->w.h.w, image.at, image.len);
    if (!ok)
        (void)kept_fail(t, "an image with %u found types, and spans of %lld "
            "bytes: %s", s->types, (long long)s->spans, plan_heard.error);
    plan_close(&s->w);
    free(image.at);
    return (ok);
}

static void set_bare(bridge_module_config_t *cfg, void *ud)
{
    const tight_t *s = ud;

    cfg->spans = s->spans;
    cfg->persistent = 1024;
}

/*
** A module that declares nothing needs 72 bytes, for the ranges that it owns.
** With them, it runs. A new version of it can fail after its first call, and its
** shutdown still finds its share: planned_see_rows.
*/
static bool try_bare(tight_t *s, rules_rng_t *r, rules_try_t *t)
{
    static const char *const GONE[] = { "pa:Gone" };
    plan_module_t m = { .identity = FIRST, .file = "planned",
        .state = set_bare, .ud = s };
    plan_t p = {};
    bool ok;

    plan_add(&p, "m %u 0", 8 * (1 + rules_below(r, 32)));
    s->tables = 1 + rules_below(r, 256);
    s->spans = 8 * (1 + (int64_t)rules_below(r, 8));
    s->w = (plan_world_t){ .wide = true, .set = set_tables, .ud = s };
    ok = !plan_open(&s->w) && plan_load(&s->w, &p, &m)
        && plan_said("do not hold a column_base of 0 types");
    s->spans = 72;
    ok = ok && !plan_load(&s->w, &p, &m)
        && !bridge_run_phase(s->w.h.w, "update")
        && !plan_is_stopped(s->w.h.w, FIRST);
    m.reload = true;
    m.losses = GONE;
    m.loss_count = 1;
    ok = (ok && plan_load(&s->w, &p, &m)
        && plan_said("it accepts the loss of 'pa:Gone'")) || kept_fail(t, "a "
        "module with no slot, and spans of %lld bytes: %s",
        (long long)s->spans, plan_heard.error);
    plan_close(&s->w);
    return (ok);
}

static void set_inside(bridge_module_config_t *cfg, void *ud)
{
    const tight_t *s = ud;

    cfg->spans = s->spans;
    cfg->scratch = 16'384 + s->pad;
}

/*
** An exclusive system makes entities in new tables, and then more rows. With
** stops, a query finds no room in the call. The call goes on, and its view is
** whole after each change: planned_grow. Then the module is stopped.
*/
static bool run_inside(tight_t *s, const plan_t *p, plan_module_t m,
    rules_try_t *t)
{
    const bool stops = s->most > 0;
    uint32_t grown[2] = {};
    bool ok;

    m.state = set_inside;
    m.ud = s;
    s->w = (plan_world_t){ .wide = true, .set = set_tables, .ud = s };
    ok = !plan_open(&s->w) && !plan_load(&s->w, p, &m);
    s->loaded = ok ? get_first_peak(s) : 0;
    ok = ok && !bridge_run_phase(s->w.h.w, "update");
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        if (!strcmp(plan_heard.r[i].text, "grown"))
            memcpy(grown, plan_heard.r[i].arg, sizeof(grown));
        else if (!strcmp(plan_heard.r[i].text, "begins"))
            s->pad = plan_heard.r[i].arg[0];
    ok = ok && grown[0] && (grown[1] != 0) == stops
        && plan_is_stopped(s->w.h.w, FIRST) == stops
        && plan_said("no longer fits in its spans") == stops;
    if (!ok)
        (void)kept_fail(t, "an exclusive system in spans of %lld bytes, %u "
            "views with no room for a query of %u bytes: %s",
            (long long)s->spans, grown[1], grown[0], plan_heard.error);
    s->most = grown[0];
    plan_close(&s->w);
    return (ok);
}

/* The exclusive system comes after at of the more other systems. */
static void plan_inside(plan_t *p, const tight_t *s, rules_rng_t r)
{
    const uint32_t types = 3 + rules_below(&r, 4);
    const uint32_t more = rules_below(&r, 4);
    const uint32_t at = rules_below(&r, more + 1);
    const uint32_t oper = rules_below(&r, 2) ? BRIDGE_CHANGED : BRIDGE_AND;
    char before[8] = "-";

    for (uint32_t k = 0; k < types; k++)
        plan_add(p, "t 1 1 4 4 %s { uint32_t v; }", GRANTS[k]);
    plan_add(p, "t 1 1 8 8 pa:To { bridge_ref_clear_t to; }");
    plan_add(p, "n 4 %u %lld %u", (1 << types) + rules_below(&r, 200),
        (long long)s->spans, rules_below(&r, 1 << (types - 1)));
    for (uint32_t k = 0; k <= more; k++) {
        if (k == at)
            plan_add(p, "k update %u 0.1.%u %s %.*s",
                (uint32_t)BRIDGE_RUN_EXCLUSIVE, oper, before,
                (int)(2 * types + 1), "0,1,2,3,4,5,6");
        else if (k && rules_below(&r, 2))
            plan_add(p, "k update %u %u.1.1,0.1.%u %s -",
                (uint32_t)BRIDGE_RUN_SHARED, types,
                (uint32_t)BRIDGE_TARGET_AND, before);
        else
            plan_add(p, "k update %u %u.1.1 %s -",
                (uint32_t)BRIDGE_RUN_SHARED, rules_below(&r, types), before);
        (void)snprintf(before, sizeof(before), "%u", k);
    }
}

/*
** The spans have room for all that the queries need, or for a part of it. They
** can end where the memory of the module ends, so a write past them ends the
** program.
*/
static bool try_inside(tight_t *s, rules_rng_t *r, rules_try_t *t)
{
    const rules_rng_t same = *r;
    plan_module_t m = { .identity = FIRST, .file = "planned",
        .spawns = 512, .split = 1 + 2 * rules_below(r, 2),
        .fails = rules_below(r, 2) != 0 };
    plan_t p[3] = {};
    uint32_t place = 0;
    uint32_t need = 1 << 20;
    bool ok = true;

    s->tables = 128;
    s->loaded = 0;
    for (uint32_t i = 0; ok && i < 3; i++) {
        s->most = i == 2;
        s->spans = ((s->loaded + 7ll) & ~7ll) + (i < 2 ? (need + 7) & ~7u
            : 8 * rules_below(r, need / 8));
        s->pad = i && rules_below(r, 4) ? TIGHT_PAGE - (uint32_t)(place
            + s->spans) % TIGHT_PAGE : 0;
        plan_inside(&p[i], s, same);
        ok = run_inside(s, &p[i], m, t);
        place = i ? place : s->pad;
        need = i ? need : s->most;
    }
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
    ok = ok && try_late(&s, &r, t) && try_found(&s, &r, t)
        && try_bare(&s, &r, t) && try_inside(&s, &r, t);
    return (ok && run_readers(&s, TIGHT_SETS, 1 << 16, t)
        && run_readers(&s, rules_below(&r, TIGHT_SETS), (s.most + 7ll)
        & ~7ll, t));
}
