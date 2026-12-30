/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "../modules/played.h"
#include "rules_olds.h"

const char *const OLDS_NAMES[OLDS_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pb:T3", "pb:T4", "pb:T5" };
const char OLDS_GO[] = "pa:Go";

/* The parts of a kind: a, then b if it can go, then the field more. */
static const struct {
    const char *a;
    const char *b;
    const char *more;
    uint32_t size[3];
    uint32_t align;
    uint32_t layout;
} FORMS[OLDS_KINDS] = {
    { "uint64_t a;", " uint8_t b;", " uint64_t m;", { 8, 8, 8 }, 8, 2 },
    { "struct { bridge_items_t head; uint16_t items[3]; } l;",
        " uint32_t b;", " uint32_t m;", { 16, 4, 4 }, 4, 4 },
    { "uint64_t a; bridge_text_t t;", "", " uint64_t m;", { 16, 0, 8 }, 8, 6 },
    { "uint32_t a;", "", " uint32_t m;", { 4, 0, 4 }, 4, 1 } };

static uint32_t get_size(const olds_type_t *t)
{
    return (FORMS[t->kind].size[0] + !t->less * FORMS[t->kind].size[1]
        + t->more * FORMS[t->kind].size[2]);
}

bool olds_is_changed(const olds_type_t *a, const olds_type_t *b)
{
    return (a->storage != b->storage || a->more != b->more
        || a->less != b->less);
}

/*
** The types of module i, each at its place: the one that each observer hears,
** those that it declares, and those that it finds.
*/
void olds_state_types(olds_t *x, plan_t *p, uint32_t i, const olds_type_t *t)
{
    char all[64] = "-";
    uint32_t place = 1;
    uint32_t walks[OLDS_WALKS] = {};
    uint32_t count = 1;
    int len = 0;

    plan_add(p, i ? "f %s 4" : "t 1 1 4 4 %s { uint32_t a; }", OLDS_GO);
    for (uint32_t k = 0; k < 2 * x->types; k++) {
        const olds_type_t *c = &t[k % x->types];
        const bool finds = k >= x->types;

        if (finds ? !c->knows[i] : c->owner != i)
            continue;
        if (finds)
            plan_add(p, "f %s %u", OLDS_NAMES[k % x->types], get_size(c));
        else
            plan_add(p, "t %u %u %u %u %s { %s%s%s }", 1 + 32 * 2 * c->deletes
                + 128 * FORMS[c->kind].layout, c->storage, get_size(c),
                FORMS[c->kind].align, OLDS_NAMES[k], FORMS[c->kind].a,
                c->less ? "" : FORMS[c->kind].b, c->more
                ? FORMS[c->kind].more : "");
        if (c->storage <= BRIDGE_TOGGLE && count < OLDS_WALKS)
            walks[count++] = place;
        x->place[i][k % x->types] = place;
        len += snprintf(all + len, sizeof(all) - (size_t)len, "%s%u",
            len ? "," : "", place++);
    }
    for (uint32_t n = 0; n < count; n++)
        plan_add(p, "s update %u.1.1 - -", walks[n]);
    plan_add(p, "a 1 0,%s", all);
    plan_add(p, "o %u 0.1.1 - - -", OLDS_HEARS);
}

/* The entities of the start, which have the turns from 1 in each instance. */
void olds_state_ids(const uint64_t *id, plan_t *p)
{
    char line[PLAN_LINE];
    int len = 0;

    for (uint32_t k = 0; k < OLDS_IDS; k++)
        len += snprintf(line + len, sizeof(line) - (size_t)len, "%s%u,%u",
            len ? "," : "", (uint32_t)(id[k] >> 32), (uint32_t)id[k]);
    plan_add(p, "i %s", line);
}

/*
** The actor 7 is shutdown, and the actor 6 is reload. In a phased world, the
** system ca of module i makes the calls at its run i + 1. So those of the second
** module come after the barrier of the first ones, as 2 shutdowns do. A phase
** gives the slot of a find after its barrier, so it makes none.
*/
void olds_state_calls(const olds_t *x, plan_t *p, enum olds_phase phase,
    uint32_t i)
{
    const bool phased = phase == OLDS_ENDS && x->way == OLDS_PHASED;
    char line[PLAN_LINE] = "";
    int len = 0;

    for (uint32_t n = 0; n < x->call_count[phase][i]; n++) {
        const olds_call_t *c = &x->calls[phase][i][n];

        if (phased && c->op == PLAYED_FIND)
            continue;
        len += snprintf(line + len, sizeof(line) - (size_t)len,
            "%s%u,%u,%u,%u", len ? "," : "", c->op, c->turn, c->op
            == PLAYED_CLONE ? 1 : c->type == OLDS_NONE ? 0
            : x->place[i][c->type], c->seed);
    }
    if (len)
        plan_add(p, "c %u %u %s", phased ? 0 : phase == OLDS_ENDS ? 7 : 6,
            phased ? i + 1 : 1, line);
}

/* A version of before: each module declares its types in their first form. */
static void draw_was(olds_t *x, rules_rng_t *r)
{
    for (uint32_t k = 0; k < x->types; k++) {
        olds_type_t *t = &x->was[k];

        *t = (olds_type_t){ .kind = rules_below(r, OLDS_KINDS),
            .storage = 1 + rules_below(r, 4), .owner = k / OLDS_EACH,
            .deletes = !rules_below(r, 3) };
        if (t->kind == OLDS_MESSAGE)
            t->storage = BRIDGE_MESSAGE;
        t->knows[1] = !t->owner && rules_below(r, 2) && x->modules > 1;
        for (uint32_t e = 0; e < OLDS_IDS; e++) {
            x->start[e][k] = t->storage != BRIDGE_MESSAGE && rules_below(r, 3)
                ? 1 + rules_below(r, 1000) : 0;
            x->off[e][k] = x->start[e][k] && t->storage == BRIDGE_TOGGLE
                && !rules_below(r, 3);
        }
    }
    for (uint32_t e = 0; e < OLDS_IDS; e++)
        x->goes[e] = rules_below(r, 2);
}

/* Few losses are accepted without a cause, and few moves cannot be made. */
static void draw_to(olds_t *x, rules_rng_t *r)
{
    for (uint32_t k = 0; k < x->types; k++) {
        const olds_type_t *was = &x->was[k];
        olds_type_t *t = &x->to[k];
        const uint32_t way = rules_below(r, 8);

        *t = *was;
        for (uint32_t i = 0; i < x->modules; i++)
            t->knows[i] = i != was->owner && rules_below(r, 2);
        if (way == 0)
            t->owner = OLDS_NONE;
        if (way < 3)
            continue;
        t->more = way < 6;
        if (was->storage == BRIDGE_MESSAGE)
            continue;
        if (way > 4)
            t->storage = rules_below(r, 6) ? 1 + rules_below(r, 4)
                : was->kind != OLDS_VALUE || rules_below(r, 2)
                ? BRIDGE_SINGLETON : BRIDGE_MESSAGE;
        t->less = was->kind < OLDS_TEXT && !rules_below(r, 5);
        t->accepts[1] = t->less && rules_below(r, 4);
        t->accepts[0] = was->storage == BRIDGE_TOGGLE
            && t->storage != BRIDGE_TOGGLE && rules_below(r, 4);
    }
}

/* What a call can name: a type of a phase that its module knows, or none. */
static uint32_t draw_type(const olds_t *x, enum olds_phase phase, uint32_t i,
    rules_rng_t *r)
{
    const olds_type_t *t = phase == OLDS_NEXT ? x->to : x->was;
    const uint32_t k = rules_below(r, x->types);
    const bool fits = t[k].storage < BRIDGE_SINGLETON || (phase != OLDS_NEXT
        && t[k].storage == BRIDGE_MESSAGE);

    return (fits && (t[k].owner == i || t[k].knows[i]) ? k : OLDS_NONE);
}

/*
** The calls of a module in a phase, on the entities of the start and on those
** that it made before. A type that it only found has no layout there, so its
** values are 0. The type of the next version has a value of 0 too.
*/
static void draw_calls(olds_t *x, enum olds_phase phase, uint32_t i,
    rules_rng_t *r)
{
    static const uint32_t OPS[8] = { PLAYED_ATTACH, PLAYED_ATTACH,
        PLAYED_ATTACH, PLAYED_DETACH, PLAYED_RESIZE, PLAYED_CLONE,
        PLAYED_DESTROY, PLAYED_SPAWN };
    const uint32_t n = rules_below(r, OLDS_PLAYS + 1);
    uint32_t made = OLDS_IDS;

    for (uint32_t c = 0; c < n; c++) {
        olds_call_t call = { OPS[rules_below(r, 8)], 1 + rules_below(r, made),
            draw_type(x, phase, i, r), 1 + rules_below(r, 1000) };
        const bool bare = call.op == PLAYED_SPAWN || call.op == PLAYED_DESTROY
            || call.op == PLAYED_CLONE;
        const olds_type_t *t = &x->was[call.type % OLDS_TYPES];

        if ((phase == OLDS_NEXT && call.op != PLAYED_SPAWN
            && call.op != PLAYED_ATTACH) || (call.type == OLDS_NONE
            && call.op == PLAYED_RESIZE))
            continue;
        if (!bare && call.type == OLDS_NONE) {
            call.seed = 0;
            x->calls[phase][i][x->call_count[phase][i]++] = call;
            continue;
        }
        if (!bare && t->storage == BRIDGE_MESSAGE)
            call.op = PLAYED_SEND;
        if (call.op == PLAYED_RESIZE && (t->owner != i || (t->kind != OLDS_LIST
            && t->kind != OLDS_TEXT)))
            continue;
        if (!bare && (t->owner != i || phase == OLDS_NEXT))
            call.seed = 0;
        if (call.op == PLAYED_RESIZE)
            call.seed = rules_below(r, 6);
        if (call.op == PLAYED_SPAWN || call.op == PLAYED_CLONE) {
            made++;
            x->born[phase][i]++;
        }
        x->calls[phase][i][x->call_count[phase][i]++] = call;
    }
}

static void add_call(olds_t *x, enum olds_phase phase, uint32_t i,
    const olds_call_t *call)
{
    if (x->call_count[phase][i] < OLDS_CALLS)
        x->calls[phase][i][x->call_count[phase][i]++] = *call;
}

/*
** 1 type with 1 carrier becomes a singleton, or one with no carrier becomes a
** message or loses its field b, which the config can accept for no row. No other
** type changes. Then each change that gives it a carrier more makes the move
** impossible.
*/
static void lean_full(olds_t *x, rules_rng_t *r)
{
    const uint32_t first = rules_below(r, x->types);
    const uint32_t k = x->was[first].kind == OLDS_VALUE ? first
        : rules_below(r, x->types);
    const uint32_t i = x->was[k].owner;
    const uint32_t e = rules_below(r, OLDS_IDS);
    olds_call_t call = { PLAYED_ATTACH, 1 + (e + 1) % OLDS_IDS, k,
        1 + rules_below(r, 1000) };
    const uint32_t way = x->was[k].kind == OLDS_VALUE ? rules_below(r, 3) : 0;

    if (x->was[k].kind == OLDS_MESSAGE)
        return;
    for (uint32_t n = 0; n < x->types; n++)
        x->to[n] = x->was[n];
    x->to[k].less = way == 2;
    x->to[k].accepts[1] = way == 2 && e % 2;
    if (way < 2)
        x->to[k].storage = way ? BRIDGE_MESSAGE : BRIDGE_SINGLETON;
    for (uint32_t n = 0; n < OLDS_IDS; n++) {
        x->start[n][k] = n == e && !way ? 1 + rules_below(r, 1000) : 0;
        x->off[n][k] = false;
    }
    memset(x->call_count, 0, sizeof(x->call_count));
    memset(x->born, 0, sizeof(x->born));
    add_call(x, OLDS_ENDS, i, &call);
}

/* The first module finds a type of the second one, which it does not keep. */
static void lean_found(olds_t *x, rules_rng_t *r)
{
    const uint32_t k = OLDS_EACH + rules_below(r, OLDS_EACH);
    olds_call_t call = { PLAYED_ATTACH, 1 + rules_below(r, OLDS_IDS), k, 0 };

    if (x->modules < 2 || x->was[k].kind == OLDS_MESSAGE)
        return;
    for (uint32_t n = 0; n < x->types; n++)
        x->to[n] = x->was[n];
    x->to[k].owner = OLDS_NONE;
    x->to[k].knows[0] = true;
    memset(x->call_count[OLDS_NEXT], 0, sizeof(x->call_count[OLDS_NEXT]));
    memset(x->born[OLDS_NEXT], 0, sizeof(x->born[OLDS_NEXT]));
    add_call(x, OLDS_NEXT, 0, &call);
    call.seed = 1 + rules_below(r, 1000);
    call.turn = 1 + rules_below(r, OLDS_IDS);
    add_call(x, OLDS_ENDS, 1, &call);
}

/* In its shutdown, a module finds each type of its own by its name. */
static void add_finds(olds_t *x)
{
    for (uint32_t k = 0; k < x->types; k++)
        add_call(x, OLDS_ENDS, x->was[k].owner, &(olds_call_t){ PLAYED_FIND,
            k, k, x->was[k].owner });
}

void olds_draw(olds_t *x, rules_rng_t *r)
{
    static const bridge_order_t ORDER[1] = { { "pa:one:ca", "pb:two:ca" } };

    *x = (olds_t){ .w = { .wide = true, .roomy = true, .order = ORDER,
        .order_count = 1 },
        .modules = 1 + rules_below(r, 2) };
    x->types = OLDS_EACH * x->modules;
    draw_was(x, r);
    draw_to(x, r);
    for (uint32_t phase = 0; phase < OLDS_PHASES; phase++)
        for (uint32_t i = 0; i < x->modules; i++)
            if (phase == OLDS_NEXT || rules_below(r, 4))
                draw_calls(x, phase, i, r);
    if (!rules_below(r, 4))
        lean_full(x, r);
    else if (!rules_below(r, 3))
        lean_found(x, r);
    add_finds(x);
    x->fails = !rules_below(r, 3);
}
