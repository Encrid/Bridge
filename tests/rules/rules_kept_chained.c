/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"

/*
** A clone in the phase that makes its source copies nothing: the source has no
** component before the barrier. So a world where a module makes such a clone
** gives the image of a twin world, where the source is an old entity with no
** component. The source is a clone of the same module, or one of the module
** before it. Both modules also attach values to the sources and to the copies.
*/
constexpr uint32_t CHAINED_TYPES = 8;
constexpr uint32_t CHAINED_CALLS = 14;
constexpr uint32_t CHAINED_COPIES = 2;
constexpr uint32_t CHAINED_LINKS = 3;

static const char *const CHAINED_NAMES[2] = { "pa:one@0.1.0",
    "pb:two@0.1.0" };
static const char *const CHAINED_GRANTS[CHAINED_TYPES] = { "pa:T0", "pa:T1",
    "pa:T2", "pa:T3", "pa:T4", "pa:T5", "pa:T6", "pa:T7" };

static const bridge_order_t CHAINED_ORDER = { "pa:one:ca", "pb:two:ca" };

typedef struct {
    uint32_t w[CHAINED_CALLS][PLAYED_WORDS];
    uint32_t count;
} chained_calls_t;

/* The calls of the first phase, and those of each module in the second. */
typedef struct {
    plan_t types;
    chained_calls_t first;
    chained_calls_t then[2];
    uint64_t ids[2 * CHAINED_COPIES];
} chained_t;

static void add(chained_calls_t *c, uint32_t kind, uint32_t turn,
    uint32_t what, uint32_t seed)
{
    const uint32_t w[PLAYED_WORDS] = { kind, turn, what, seed };

    memcpy(c->w[c->count++], w, sizeof(w));
}

/* Each layout, in a storage that takes it. */
static void draw_types(chained_t *s, rules_rng_t *r)
{
    static const enum bridge_storage KEPT[4] = { BRIDGE_TABLE,
        BRIDGE_SPARSE_SET, BRIDGE_TOGGLE, BRIDGE_DIRECT_INDEXED };
    const uint32_t turn = rules_below(r, 4);

    for (uint32_t k = 0; k < CHAINED_TYPES; k++) {
        const played_layout_t *l = &PLAYED[k % PLAYED_LAYOUTS];

        plan_add(&s->types, "t %u %u %u %u pa:T%u %s", (l->size
            ? BRIDGE_STRUCT : BRIDGE_TAG) + 128u * (k % PLAYED_LAYOUTS),
            (uint32_t)KEPT[(k + k / 4 + turn) % 4], l->size, l->align, k,
            l->desc);
    }
}

/*
** Attaches to the entities from a turn on. Each second call gives the same
** type to the copy of the entity before it. Half of the types have a list.
*/
static void draw_values(chained_calls_t *c, uint32_t from, uint32_t most,
    rules_rng_t *r)
{
    uint32_t type = 0;
    uint32_t turn = 0;

    while (c->count < CHAINED_CALLS) {
        if (c->count % 2) {
            turn = (turn + CHAINED_COPIES) % most;
        } else {
            type = rules_below(r, 2) ? 4 + 2 * rules_below(r, 2)
                : rules_below(r, CHAINED_TYPES);
            turn = rules_below(r, most);
        }
        add(c, PLAYED_ATTACH, from + turn, type, rules_below(r, 5)
            * rules_below(r, 1000));
    }
}

/*
** The turns 1 and 2 are the sources, and 3 and 4 have no component. Each later
** pair is a clone of the pair before it. The second module knows the turns 3
** to 6 as 1 to 4.
*/
static void draw(chained_t *s, rules_rng_t *r)
{
    *s = (chained_t){};
    draw_types(s, r);
    for (uint32_t i = 0; i < 2 * CHAINED_COPIES; i++)
        add(&s->first, PLAYED_SPAWN, 0, 0, 0);
    draw_values(&s->first, 1, CHAINED_COPIES, r);
    add(&s->then[0], PLAYED_CLONE, 1, CHAINED_COPIES, 0);
    for (uint32_t i = 2; i <= CHAINED_LINKS; i++)
        add(&s->then[0], PLAYED_CLONE, 1 + i * CHAINED_COPIES,
            CHAINED_COPIES, 0);
    draw_values(&s->then[0], 1 + 2 * CHAINED_COPIES, CHAINED_LINKS
        * CHAINED_COPIES, r);
    add(&s->then[1], PLAYED_CLONE, 1 + CHAINED_COPIES, CHAINED_COPIES, 0);
    draw_values(&s->then[1], 1 + CHAINED_COPIES, 2 * CHAINED_COPIES, r);
}

/* A twin takes the pair with no component as the source of each clone. */
static void plan_calls(plan_t *p, const chained_calls_t *c, uint32_t run,
    uint32_t bare)
{
    char line[PLAN_LINE];
    int at = snprintf(line, sizeof(line), "c 0 %u ", run);

    for (uint32_t i = 0; i < c->count; i++)
        at += snprintf(line + at, sizeof(line) - (size_t)at, "%s%u,%u,%u,%u",
            i ? "," : "", c->w[i][0], bare && c->w[i][0] == PLAYED_CLONE
            && c->w[i][1] > bare ? bare : c->w[i][1], c->w[i][2],
            c->w[i][3]);
    plan_add(p, "%s", line);
}

static bool load(plan_world_t *w, const chained_t *s, uint32_t i, bool twin)
{
    const plan_module_t m = { .identity = CHAINED_NAMES[i],
        .file = i ? "planned-two" : "planned", .spawns = 32,
        .grants = CHAINED_GRANTS, .grant_count = i * CHAINED_TYPES };
    char ids[8 * CHAINED_COPIES * 12] = "";
    plan_t p = s->types;

    plan_add(&p, "a %u 0,1,2,3,4,5,6,7", (uint32_t)BRIDGE_RUN_SHARED);
    if (!i) {
        plan_calls(&p, &s->first, 1, 0);
        plan_calls(&p, &s->then[0], 2, twin ? 1 + CHAINED_COPIES : 0);
        return (!plan_load(w, &p, &m));
    }
    for (uint32_t k = 0; k < 2 * CHAINED_COPIES; k++)
        snprintf(ids + strlen(ids), 24, "%s%u,%u", k ? "," : "",
            (uint32_t)(s->ids[k] >> 32), (uint32_t)s->ids[k]);
    plan_add(&p, "i %s", ids);
    plan_calls(&p, &s->then[1], 2, twin ? 1 : 0);
    return (!plan_load(w, &p, &m));
}

/* The ids of the turns 3 to 6 of the first module. */
static bool learn(chained_t *s)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < plan_heard.count; i++) {
        const plan_record_t *k = &plan_heard.r[i];

        if (strcmp(k->text, "made") || strcmp(k->identity, CHAINED_NAMES[0])
            || n++ < CHAINED_COPIES || n > 3 * CHAINED_COPIES)
            continue;
        s->ids[n - 1 - CHAINED_COPIES] = (uint64_t)k->arg[0] << 32 | k->arg[1];
    }
    return (n >= 3 * CHAINED_COPIES);
}

static bool run(plan_world_t *w, const chained_t *s, bool twin,
    rules_try_t *t)
{
    plan_forget();
    *w = (plan_world_t){ .wide = true, .order = &CHAINED_ORDER,
        .order_count = 1 };
    if (plan_open(w) || !load(w, s, 0, twin) || !load(w, s, 1, twin)
        || bridge_run_phase(w->h.w, "update"))
        return (kept_fail(t, "no chain: %s", plan_heard.error));
    return (!bridge_run_phase(w->h.w, "update") || kept_fail(t, "no phase: "
        "%s", plan_heard.error));
}

bool rules_kept_chained(rules_rng_t *r, rules_try_t *t)
{
    static plan_world_t w[3];
    static chained_t s;
    rules_bytes_t b[2] = {};
    bool ok;

    draw(&s, r);
    ok = run(&w[2], &s, true, t) && (learn(&s) || kept_fail(t, "a module "
        "tells no clone"));
    plan_close(&w[2]);
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = run(&w[i], &s, i != 0, t);
    for (uint32_t i = 0; ok && i < 2; i++)
        b[i] = rules_take(w[i].h.w, -1);
    ok = ok && rules_same(b[0], b[1], t, "a world with clones of clones");
    for (uint32_t i = 0; i < 2; i++) {
        free(b[i].at);
        plan_close(&w[i]);
    }
    return (ok);
}
