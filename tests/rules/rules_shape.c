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
** Two worlds of 1 drawn deployment, and in the second one 1 part is
** different. An image of the first one goes into the second one exactly
** when the part is not of the shape. Then the 2 worlds have 1 checksum and
** 1 order of the systems, and take the next delta. Else the line names what
** differs, the second world stays as it was, and it refuses the delta too.
*/
constexpr uint32_t SHAPE_TYPES = 4;
constexpr uint32_t SHAPE_ENTITIES = 6;
constexpr int SHAPE_SYSTEMS = 16;
constexpr uint32_t SHAPE_MOVED = 4;

enum shape_part {
    PART_NONE, PART_THREADS, PART_PROFILE, PART_VALIDATE, PART_GAP,
    PART_STACK, PART_SPAWNS, PART_RELOAD, PART_ENTITIES, PART_TABLES,
    PART_TYPES, PART_SYSTEMS, PART_TERMS, PART_MODULES,
    PART_PERSISTENT, PART_COLUMNS, PART_SETS, PART_DIRECT, PART_REFERENCES,
    PART_HEAP, PART_MESSAGES, PART_PASSES, PART_GROWTH, PART_FILL,
    PART_RETRY, PART_KEEP, PART_TRACK, PART_PHASE, PART_PHASE_MORE,
    PART_RANGE, PART_RANGE_NAME, PART_PAIR, PART_PAIR_TURNED, PART_ORDER,
    PART_VERSION, PART_COUNT, PART_SPLIT, PART_SIZE, PART_STORAGE,
    PART_NAME, PART_MOVED, PART_ONE_MORE, PART_ONE_SYSTEM,
    PART_OTHER_SYSTEM, PART_RANGE_FIRST, PART_PAIR_FROM, PARTS
};
constexpr uint32_t SAMES = PART_RELOAD + 1;

typedef struct {
    plan_world_t w;
    enum shape_part part;
    bool second;
    uint32_t systems[2];
    uint32_t storage[SHAPE_TYPES];
    const char *phases[3];
    bridge_order_t pairs[2];
    bridge_range_t ranges[2];
} shape_t;

static const char *const NAMES[SHAPE_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3" };

static uint32_t reached[2];

static bool has(const shape_t *s, enum shape_part part)
{
    return (s->second && s->part == part);
}

static void set_budget(shape_t *s, bridge_budget_t *b)
{
    b->sparse_sets = SHAPE_TYPES + 1 + 4 * has(s, PART_SETS);
    b->direct_indexed = 4 + 4 * has(s, PART_DIRECT);
    b->references = 64 + 64 * has(s, PART_REFERENCES);
    b->entities *= 1 + has(s, PART_ENTITIES);
    b->tables += has(s, PART_TABLES);
    b->types += has(s, PART_TYPES);
    b->systems += has(s, PART_SYSTEMS);
    b->terms += has(s, PART_TERMS);
    b->modules += has(s, PART_MODULES);
    b->persistent *= 1 + has(s, PART_PERSISTENT);
    b->columns *= 1 + has(s, PART_COLUMNS);
    b->heap *= 1 + has(s, PART_HEAP);
    b->messages *= 1 + has(s, PART_MESSAGES);
}

/* The parts of the config of a world. The first ones are not of the shape. */
static void set_config(host_t *h, void *ud)
{
    shape_t *s = ud;
    bridge_config_t *c = &h->cfg;

    set_budget(s, &c->budget);
    c->threads += has(s, PART_THREADS);
    c->profile = has(s, PART_PROFILE) ? BRIDGE_TRUE : BRIDGE_FALSE;
    c->validate = has(s, PART_VALIDATE) ? BRIDGE_TRUE : BRIDGE_FALSE;
    c->failure_gap = has(s, PART_GAP) ? 7 : c->failure_gap;
    c->stack *= 1 + has(s, PART_STACK);
    c->observer_passes += has(s, PART_PASSES);
    c->table_growth += has(s, PART_GROWTH);
    c->table_hash_fill += has(s, PART_FILL);
    c->table_retry += has(s, PART_RETRY);
    c->table_keep += has(s, PART_KEEP);
    c->track_changes = has(s, PART_TRACK) ? BRIDGE_FALSE : BRIDGE_TRUE;
    s->phases[0] = "update";
    s->phases[1] = has(s, PART_PHASE) ? "shown" : "present";
    s->phases[2] = "late";
    c->phases = s->phases;
    c->phase_count = 2 + has(s, PART_PHASE_MORE);
    s->ranges[0] = (bridge_range_t){ .first = 1000
        + has(s, PART_RANGE_FIRST), .count = 100 + has(s, PART_RANGE)
        - has(s, PART_RANGE_FIRST) };
    s->ranges[1] = (bridge_range_t){ .module = has(s, PART_RANGE_NAME)
        ? "pb:two" : "pa:one", .first = 2000, .count = 100 };
    c->ranges = s->ranges;
    c->range_count = 2;
    s->pairs[0] = (bridge_order_t){ "pa:one:sa", "pb:two:sa" };
    if (has(s, PART_PAIR_TURNED))
        s->pairs[0] = (bridge_order_t){ "pb:two:sa", "pa:one:sa" };
    s->pairs[1] = (bridge_order_t){ has(s, PART_PAIR_FROM) ? "pb:two:sa"
        : "pa:one:sa", has(s, PART_PAIR) ? "pd:none:sb" : "pd:none:sc" };
    c->order = s->pairs;
    c->order_count = 2;
}

/* The types of the first module. Both of them declare the first type. */
static void plan_types(const shape_t *s, plan_t *p, uint32_t module)
{
    const uint32_t n = module ? 1 : SHAPE_TYPES + has(s, PART_ONE_MORE);

    for (uint32_t i = 0; i < n; i++) {
        const uint32_t k = !module && i > 1 && i < 4 && has(s, PART_MOVED)
            ? 5 - i : i;
        const bool wide = k == 1 && has(s, PART_SIZE);
        const uint32_t kept = k == 1 && has(s, PART_STORAGE)
            ? s->storage[1] % 2 + 1 : s->storage[k % SHAPE_TYPES];

        plan_add(p, "t 1 %u %u 4 pa:%s%u { uint32_t v%s; }", kept,
            wide ? 8 : 4, k == 1 && has(s, PART_NAME) ? "U" : "T", k,
            wide ? "[2]" : "");
    }
}

/* The copies of a library share their state, so each world has its own. */
static bool load(shape_t *s, uint32_t module, bool reload)
{
    static const char *const FILES[2][2] = { { "planned", "planned-two" },
        { "planned-three", "planned-four" } };
    plan_module_t m = { .identity = module ? "pb:two@0.1.0" : has(s,
        PART_VERSION) ? "pa:one@0.1.1" : "pa:one@0.1.0", .file
        = FILES[s->second][module], .grants = NAMES, .grant_count = module,
        .split = !module && has(s, PART_SPLIT) ? 2 : 1, .spawns = 64
        + has(s, PART_SPAWNS), .reload = reload };
    const uint32_t more = has(s, PART_ONE_SYSTEM) && !module;
    const uint32_t moved = has(s, PART_OTHER_SYSTEM);
    const uint32_t systems = s->systems[module] + more + (module ? -moved
        : moved);
    plan_t p = {};

    plan_types(s, &p, module);
    if (module)
        plan_add(&p, "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_LEAVE);
    for (uint32_t i = 0; i < systems; i++)
        plan_add(&p, "s update 0.1.1 - -");
    return (plan_load(&s->w, &p, &m) == 0);
}

static bool open_world(shape_t *s, rules_try_t *t)
{
    const bool turned = has(s, PART_ORDER);
    plan_module_t third = { .identity = "pc:three@0.1.0",
        .file = "planned-three" };
    plan_t empty = {};
    bool ok;

    s->w = (plan_world_t){ .set = set_config, .ud = s };
    ok = !plan_open(&s->w) && load(s, turned, false)
        && load(s, !turned, false);
    if (ok && has(s, PART_COUNT))
        ok = !plan_load(&s->w, &empty, &third);
    if (ok && has(s, PART_RELOAD))
        ok = load(s, 0, true);
    return (ok || kept_fail(t, "part %u: no world: %s", s->part,
        plan_heard.error));
}

/* The host makes entities with random types, and then a frame runs. */
static bool play(shape_t *s, rules_rng_t *r)
{
    static const uint32_t zero[2];
    uint64_t ids[SHAPE_ENTITIES];
    bridge_edit_t e[2 * SHAPE_ENTITIES];
    uint32_t n = 0;

    if (bridge_spawn(s->w.h.w, "pa:one@0.1.0", ids, SHAPE_ENTITIES))
        return (false);
    for (uint32_t i = 0; i < SHAPE_ENTITIES; i++)
        for (uint32_t k = 0; k < 2; k++)
            if (rules_below(r, 3))
                e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                    plan_find_type(s->w.h.w, NAMES[2 * k + rules_below(r,
                    2)]), ids[i], zero };
    return ((!n || !bridge_write(s->w.h.w, "pa:one@0.1.0", e, n))
        && !bridge_run_phase(s->w.h.w, "update"));
}

/* What the line of a refusal names, or the hash of the shape. */
static const char *say_what(const shape_t *s)
{
    if (s->part >= PART_ORDER && s->part <= PART_SPLIT)
        return ("its modules differ from the modules of this world");
    if (s->part == PART_ONE_MORE)
        return ("it holds another count of types");
    if (s->part == PART_ONE_SYSTEM)
        return ("it holds another count of systems");
    if (s->part == PART_OTHER_SYSTEM)
        return ("it names a system that this world does not have");
    if (s->part == PART_SIZE)
        return ("type 'pa:T1' is 4 bytes in the image and 8 bytes in this "
            "world");
    if (s->part == PART_STORAGE)
        return ("type 'pa:T1' has other fields or another storage in the "
            "image");
    if (s->part == PART_NAME)
        return ("type 'pa:T1' of the image is not in this world");
    if (s->part < PART_ORDER || s->part >= PART_RANGE_FIRST)
        return ("its budget, its knobs or its phases differ from this world");
    return ("type 'pa:T2' is at id ");
}

static bool same_systems(const shape_t *a, const shape_t *b)
{
    bridge_system_row_t row[2][SHAPE_SYSTEMS];
    const int n = bridge_list_systems(a->w.h.w, row[0], SHAPE_SYSTEMS);

    if (n != bridge_list_systems(b->w.h.w, row[1], SHAPE_SYSTEMS))
        return (false);
    for (int i = 0; i < n; i++)
        if (strcmp(row[0][i].identity, row[1][i].identity)
            || strcmp(row[0][i].name, row[1][i].name))
            return (false);
    return (true);
}

static bool apply(shape_t *a, shape_t *b, rules_bytes_t image, bool want,
    const char *says, rules_try_t *t)
{
    uint64_t sums[3] = {};
    int refused;

    (void)bridge_checksum(b->w.h.w, &sums[0]);
    (void)bridge_checksum(a->w.h.w, &sums[2]);
    plan_forget();
    refused = bridge_apply_image(b->w.h.w, image.at, (uint64_t)image.len);
    (void)bridge_checksum(b->w.h.w, &sums[1]);
    reached[want]++;
    if (want == (refused != 0))
        return (kept_fail(t, "part %u: the apply gives %d, and the shape is "
            "%s: %s", b->part, refused, want ? "the same" : "another one",
            plan_heard.error));
    if (!want && (sums[0] != sums[1] || !strstr(plan_heard.error, says)))
        return (kept_fail(t, "part %u: a refusal must say \"%s\" and change "
            "nothing, and it says: %s", b->part, says, plan_heard.error));
    if (want && (sums[1] != sums[2] || !same_systems(a, b)))
        return (kept_fail(t, "part %u: the worlds differ after an apply",
            b->part));
    return (true);
}

/*
** An image tells the hash of the shape of its world after its length, and only
** worlds of 1 shape give the same: docs/extern/bridge.h.md, *bridge_take_image*.
*/
static bool judge_hash(const shape_t *a, const shape_t *b, rules_try_t *t)
{
    const rules_bytes_t x = rules_take(a->w.h.w, -1);
    const rules_bytes_t y = rules_take(b->w.h.w, -1);
    const bool ok = x.at && y.at
        && !memcmp(x.at + INPUTS_SHAPE, y.at + INPUTS_SHAPE, 8)
            == (b->part < SAMES);

    free(x.at);
    free(y.at);
    return (ok || kept_fail(t, "part %u: the 2 images must have %s hash of "
        "the shape", b->part, b->part < SAMES ? "1" : "another"));
}

/* The image of the first world, then a delta that follows it. */
static bool carry(shape_t *a, shape_t *b, rules_rng_t *r, rules_try_t *t)
{
    const bool same = b->part < SAMES;
    const bool modules = b->part >= PART_ORDER && b->part <= PART_SPLIT;
    const bool wrong = t->flag && !strcmp(t->flag, "same");
    rules_bytes_t image = rules_take(a->w.h.w, -1);
    const int64_t tick = bridge_read_tick(a->w.h.w);
    const char *says = say_what(b);
    bool ok = apply(a, b, image, same || wrong, says, t);

    free(image.at);
    if (!ok || !play(a, r))
        return (ok ? kept_fail(t, "no frame: %s", plan_heard.error) : ok);
    image = rules_take(a->w.h.w, tick);
    ok = apply(a, b, image, same, modules ? says : "the image is refused: ",
        t);
    free(image.at);
    return (ok);
}

/*
** Seed n takes part n, and draws the deployment. A reload in the second world
** only gives it another order of the systems, so an apply must turn it back.
*/
bool rules_shape(rules_try_t *t)
{
    static shape_t s[2];
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 23 };
    bool ok;

    memset(s, 0, sizeof(s));
    memset(reached, 0, sizeof(reached));
    s[0].part = (enum shape_part)(t->seed % PARTS);
    for (uint32_t i = 0; i < 2; i++)
        s[0].systems[i] = 1 + i + rules_below(&r, 3);
    for (uint32_t i = 0; i < SHAPE_TYPES; i++)
        s[0].storage[i] = 1 + rules_below(&r, 2);
    s[1] = s[0];
    s[1].second = true;
    ok = open_world(&s[0], t) && open_world(&s[1], t);
    ok = ok && (play(&s[0], &r) || kept_fail(t, "no frame: %s",
        plan_heard.error)) && judge_hash(&s[0], &s[1], t)
        && carry(&s[0], &s[1], &r, t);
    plan_close(&s[1].w);
    plan_close(&s[0].w);
    printf("shape: seed %llu: part %u, %u taken, %u refused\n",
        (unsigned long long)t->seed, s[0].part, reached[1], reached[0]);
    for (uint32_t i = 0; ok && i < SHAPE_MOVED; i++)
        ok = rules_shape_moved(&r, t);
    return (ok);
}
