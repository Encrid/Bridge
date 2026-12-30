/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

constexpr uint32_t USAGE_MODULES = 5;

static const char *const NAMES[USAGE_MODULES] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0", "pd:four@0.1.0", "sliced:sliced@0.1.0" };

typedef struct {
    plan_world_t w;
    bool loaded[USAGE_MODULES];
    uint32_t spans[USAGE_MODULES];
    uint32_t alive;
    uint32_t gaps;
    bridge_budget_t last;
} usage_t;

/* 1 key: its use, its high-water now and before, and its budget. */
typedef struct {
    const char *name;
    uint64_t used;
    uint64_t most;
    uint64_t last;
    uint64_t budget;
    bool rises;
} usage_key_t;

#define USAGE_KEY(name, rises) { #name, (uint64_t)used->name, \
    (uint64_t)most->name, (uint64_t)last->name, (uint64_t)budget->name, \
    rises }

/*
** The use is at most the high-water, which is at most the budget. It never
** falls for a key that has a mark, and is the use now for each other key. A
** budget of 0 is one that the world gives.
*/
static bool judge_keys(const bridge_budget_t *budget, bridge_budget_t *last,
    const bridge_budget_t *used, const bridge_budget_t *most, rules_try_t *t)
{
    const usage_key_t keys[13] = { USAGE_KEY(entities, true),
        USAGE_KEY(tables, true), USAGE_KEY(persistent, true),
        USAGE_KEY(columns, true), USAGE_KEY(heap, true),
        USAGE_KEY(messages, true), USAGE_KEY(types, false),
        USAGE_KEY(systems, false), USAGE_KEY(modules, false),
        USAGE_KEY(terms, false), USAGE_KEY(sparse_sets, false),
        USAGE_KEY(direct_indexed, false), USAGE_KEY(references, true) };

    for (uint32_t i = 0; i < 13; i++) {
        const usage_key_t *k = &keys[i];

        if (k->used > k->most || (k->budget && k->most > k->budget)
            || (k->rises ? k->most < k->last : k->most != k->used))
            return (kept_fail(t, "%s uses %llu of %llu, with a most of %llu "
                "that was %llu", k->name, (unsigned long long)k->used,
                (unsigned long long)k->budget, (unsigned long long)k->most,
                (unsigned long long)k->last));
    }
    *last = *most;
    return (true);
}

bool kept_usage(const host_t *h, bridge_budget_t *last, rules_try_t *t)
{
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    (void)bridge_usage(h->w, &used, &most);
    return (judge_keys(&h->cfg.budget, last, &used, &most, t));
}

/* The spans that a module of the rule stated, and those told of any other. */
static uint32_t get_spans(const usage_t *u,
    const bridge_module_usage_row_t *row)
{
    for (uint32_t i = 0; i < USAGE_MODULES; i++)
        if (!strcmp(row->identity, NAMES[i]))
            return (u->spans[i]);
    return (row->spans);
}

/* The ids that the modules hold and the entities alive are those of the world. */
static bool judge(usage_t *u, rules_try_t *t)
{
    bridge_module_usage_row_t rows[USAGE_MODULES];
    const int n = (memset(rows, 0xff, sizeof(rows)),
        bridge_module_usage(u->w.h.w, rows, USAGE_MODULES));
    bridge_budget_t used = {};
    bridge_budget_t most = {};
    uint64_t entities = u->alive;

    inputs_judge(u->w.h.w);
    if (bridge_usage(u->w.h.w, &used, &most))
        return (kept_fail(t, "bridge_usage gives an error"));
    for (int i = 0; i < n; i++) {
        entities += rows[i].entities;
        if (rows[i].spans_peak > rows[i].spans || rows[i].pad
            || rows[i].spans != get_spans(u, &rows[i]))
            return (kept_fail(t, "%s had %u bytes of spans, of %u, and a pad "
                "of %u", rows[i].identity, rows[i].spans_peak, rows[i].spans,
                rows[i].pad));
    }
    u->gaps += most.persistent > used.persistent;
    if (!judge_keys(&u->w.h.cfg.budget, &u->last, &used, &most, t))
        return (false);
    return (used.entities == entities || kept_fail(t, "%d modules hold, with "
        "%u alive, %llu ids. The world says %llu", n, u->alive,
        (unsigned long long)entities, (unsigned long long)used.entities));
}

static bool load(usage_t *u, uint32_t i, rules_rng_t *r)
{
    bridge_artifact_t a;
    const bool last = i + 1 == USAGE_MODULES;

    if (last)
        host_state_guarded(&a, NAMES[i], "sliced-none");
    else
        host_state_plain(&a, NAMES[i], nullptr);
    if (!last)
        host_name_module(&a, "planned");
    a.cfg.split = last ? (uint8_t)(2 + rules_below(r, 3)) : 1;
    a.cfg.spawns = 1 + rules_below(r, 30);
    a.cfg.persistent = 1 + rules_below(r, 200);
    a.cfg.spans += 8 * rules_below(r, 64);
    u->spans[i] = a.cfg.spans;
    return (!bridge_load(u->w.h.w, &a) && !plan_leave(&u->w));
}

/* Loads a module, unloads it, or spawns 1 entity of a loaded one. */
static bool step(usage_t *u, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t i = rules_below(r, USAGE_MODULES);
    uint64_t id;
    bool ok;

    if (!u->loaded[i]) {
        ok = load(u, i, r);
        u->loaded[i] = true;
    } else if (rules_below(r, 2)) {
        ok = !bridge_spawn(u->w.h.w, NAMES[i], &id, 1);
        u->alive++;
    } else {
        ok = !bridge_unload(u->w.h.w, NAMES[i]);
        u->loaded[i] = false;
    }
    return (ok || kept_fail(t, "a step on %s was refused: %s", NAMES[i],
        plan_heard.error));
}

/* What makes the world write all spans again, next to each other. */
enum packs { PACKS_NOT, PACKS_IMAGE, PACKS_REFUSED, PACKS_RELOAD, PACKS };

/* The same, for a later step of each walk. */
enum mores { MORES_LOAD, MORES_UNLOAD, MORES_BACK, MORES_STOP, MORES };

/*
** The model of the span region: where it ends now, the most that it had, where
** it ends with no table in the first query, and the tables of that query. When
** again is true, the next barrier writes all spans again.
*/
typedef struct {
    uint32_t spans;
    uint32_t at;
    uint32_t most;
    uint32_t base;
    uint32_t tables;
    bool again;
} spans_t;

constexpr uint32_t SPANS_SETS = 7;

static void keep_none(host_t *h, void *)
{
    h->cfg.table_keep = 1;
}

static void set_spans(bridge_module_config_t *cfg, void *ud)
{
    const spans_t *s = ud;

    cfg->spans = s->spans;
}

static uint32_t get_peak(bridge_world_t *w)
{
    bridge_module_usage_row_t row = {};

    (void)bridge_module_usage(w, &row, 1);
    return (row.spans_peak);
}

/* The entity gets the sparse sets, and T0 to T3 by the bits of the set. */
static bool give_set(bridge_world_t *w, uint64_t id, uint32_t set)
{
    static const char *const TYPES[6] = { "pa:T0", "pa:T1", "pa:T2", "pa:T3",
        "pa:S0", "pa:S1" };
    static const uint32_t VALUE = 7;
    bridge_edit_t e[6];
    uint32_t n = 0;

    for (uint32_t i = 0; i < 6; i++)
        if ((set | 3u << 4) >> i & 1)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w,
                TYPES[i]), id, &VALUE };
    return (!bridge_write(w, NAMES[0], e, n));
}

/*
** Each table that the first query walks from then on gives it a longer place,
** after all others: docs/extern/bridge.h.md, *spans_peak*. The query of the
** 2 sparse sets has 1 span from its first row on, so it stays at its place, and
** so does the first one when it loses a table. A barrier that writes all spans
** again puts them next to each other: docs/intern/storage/storage_publish.h.md.
** The last 8 bytes of base hold the 1 span of the second query, and 4 bytes of
** no use, where the first span of the first query fits.
*/
static void follow_spans(spans_t *s, bool more)
{
    s->tables += more;
    if (more)
        s->at = (s->at + 4 * s->tables + 7) & ~7u;
    if (s->again)
        s->at = s->base + ((4 * s->tables + 3) & ~7u);
    s->again = false;
    s->most = s->at > s->most ? s->at : s->most;
}

static bool judge_spans(spans_t *s, bridge_world_t *w, bool more,
    rules_try_t *t)
{
    const uint32_t peak = get_peak(w);

    follow_spans(s, more);
    return (peak == s->most || kept_fail(t, "the spans of %u tables end at %u "
        "of %u, and not at %u", s->tables, peak, s->spans, s->most));
}

/*
** The world takes its own image, refuses a module whose ids do not fit, or
** reloads a module with no type. No span of the first module changes its length.
*/
static bool pack(spans_t *s, const host_t *h, enum packs how)
{
    rules_bytes_t b = {};
    bridge_artifact_t a;
    bool ok = true;

    host_state_plain(&a, NAMES[how == PACKS_REFUSED ? 1 : 2], nullptr);
    host_name_module(&a, "ok");
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    if (how == PACKS_REFUSED)
        a.cfg.spawns = (int64_t)h->cfg.budget.entities;
    if (how == PACKS_IMAGE) {
        b = rules_take(h->w, -1);
        ok = b.at && !bridge_apply_image(h->w, b.at, (uint64_t)b.len);
        free(b.at);
    } else if (how == PACKS_REFUSED) {
        ok = bridge_load(h->w, &a) != 0;
    } else if (how == PACKS_RELOAD) {
        ok = !bridge_reload(h->w, &a, 1);
    }
    s->again = how != PACKS_NOT;
    if (how != PACKS_REFUSED)
        follow_spans(s, false);
    return (ok);
}

/*
** The world loads or unloads a module with no type, or refuses a reload of the
** first module, whose plan is p, after it declared its types again. Or it stops
** a module with no type, as the reload that shut it down has no init. An apply
** of an image packs the spans too, so no law of the reload takes one here.
*/
static bool pack_more(spans_t *s, plan_world_t *w, const plan_t *p,
    enum mores how)
{
    const plan_module_t m = { .identity = NAMES[0], .file = "planned",
        .state = set_spans, .ud = s, .reload = true, .guarded = true };
    bridge_artifact_t a;
    plan_t bad = *p;
    bool ok = true;

    host_state_plain(&a, NAMES[3], nullptr);
    host_name_module(&a, "ok");
    plan_add(&bad, "s nowhere - - -");
    if (how == MORES_LOAD)
        ok = !bridge_load(w->h.w, &a);
    else if (how == MORES_UNLOAD)
        ok = !bridge_unload(w->h.w, NAMES[2]);
    inputs_be_calm(true);
    if (how == MORES_BACK)
        ok = plan_load(w, &bad, &m) != 0;
    if (how == MORES_STOP) {
        host_state_plain(&a, NAMES[2], nullptr);
        host_name_module(&a, "noinit");
        a.cfg.reloadable = BRIDGE_TRUE;
        a.cfg.hot_reload = BRIDGE_TRUE;
        ok = bridge_reload(w->h.w, &a, 1) != 0;
    }
    inputs_be_calm(false);
    s->again = true;
    if (how != MORES_BACK)
        follow_spans(s, false);
    return (ok);
}

/*
** The sets come in the order that turn gives. 1 of them comes 2 times. The turns
** 1 to 4 have each of the packs and each of the mores, and 1 to 16 each pair.
*/
static bool walk_spans(spans_t *s, uint32_t turn, rules_try_t *t)
{
    const plan_module_t m = { .identity = NAMES[0], .file = "planned",
        .state = set_spans, .ud = s, .guarded = true };
    const uint32_t packed = 1 + turn / PACKS % 3;
    plan_world_t w = { .wide = true, .set = keep_none };
    bridge_artifact_t a;
    bridge_edit_t gone = { .kind = BRIDGE_EDIT_DESTROY };
    uint64_t ids[SPANS_SETS + 2];
    plan_t p = {};
    bool ok;

    for (uint32_t i = 0; i < 4; i++)
        plan_add(&p, "t 1 1 4 4 pa:T%u { uint32_t v; }", i);
    for (uint32_t i = 0; i < 2; i++)
        plan_add(&p, "t 1 2 4 4 pa:S%u { uint32_t v; }", i);
    plan_add(&p, "s update 0.%u.%u - -", (uint32_t)BRIDGE_READ,
        (uint32_t)BRIDGE_AND);
    plan_add(&p, "s update 4.%u.%u,5.%u.%u - -", (uint32_t)BRIDGE_READ,
        (uint32_t)BRIDGE_AND, (uint32_t)BRIDGE_READ, (uint32_t)BRIDGE_AND);
    host_state_plain(&a, NAMES[2], nullptr);
    host_name_module(&a, "ok");
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    ok = (!plan_open(&w) && !plan_load(&w, &p, &m) && !plan_leave(&w)
        && !bridge_load(w.h.w, &a)
        && !bridge_spawn(w.h.w,
        NAMES[0], ids, SPANS_SETS + 2)
        && give_set(w.h.w, ids[SPANS_SETS + 1], 0)) || kept_fail(t, "no world with %u "
        "bytes of spans: %s", s->spans, plan_heard.error);
    s->base = ok ? get_peak(w.h.w) : 0;
    s->at = s->base;
    s->most = s->base;
    for (uint32_t i = 0; ok && i <= SPANS_SETS; i++) {
        ok = give_set(w.h.w, ids[i], 1 | (i % SPANS_SETS * (1 + turn % 6)
            % SPANS_SETS) << 1) || kept_fail(t, "no table: %s", plan_heard.error);
        ok = ok && judge_spans(s, w.h.w, i < SPANS_SETS, t);
        if (ok && i == packed)
            ok = pack(s, &w.h, (enum packs)(turn % PACKS)) || kept_fail(t,
                "a world cannot write its spans again: %s", plan_heard.error);
        if (ok && i == packed + 2)
            ok = pack_more(s, &w, &p, (enum mores)((turn + (turn - 1)
                / PACKS) % MORES))
                || kept_fail(t, "a world has no other module: %s",
                    plan_heard.error);
    }
    gone.id = ids[SPANS_SETS - 1];
    ok = ok && !bridge_write(w.h.w, NAMES[0], &gone, 1)
        && judge_spans(s, w.h.w, false, t);
    plan_close(&w);
    return (ok);
}

/* The spans that a peak tells are enough: docs/extern/bridge.h.md. */
static bool try_spans(rules_try_t *t)
{
    spans_t s = { .spans = 1 << 20 };

    if (!walk_spans(&s, (uint32_t)t->seed, t))
        return (false);
    s = (spans_t){ .spans = s.most };
    return (walk_spans(&s, (uint32_t)t->seed, t));
}

/*
** What the modules hold sums to what the world uses, after each load, each
** unload and each spawn: docs/extern/bridge.h.md, *bridge_module_usage_row_t*.
*/
bool rules_usage(rules_try_t *t)
{
    static usage_t u;
    rules_rng_t r = { t->seed ^ 0xeb44accab455d165ull };
    bool ok;

    plan_room.leaves = true;
    u = (usage_t){};
    ok = !plan_open(&u.w) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < 48; i++)
        ok = step(&u, &r, t) && judge(&u, t);
    if (ok && !u.gaps)
        ok = kept_fail(t, "no unload left a gap");
    plan_close(&u.w);
    return (ok && try_spans(t) && rules_kept_pieces(&r, t));
}
