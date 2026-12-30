/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_inputs.h"
#include "rules_kept.h"

/*
** The calls that a reload makes, in a drawn order. The new instance finds types
** of before, declares them as they are or in another way, states systems, and
** queues changes of the entities of before. It can do each of these before or
** after another one. pa:Hold has a field of pa:Row. A second module can stay
** with 1 of the types, or it reloads in the same group and finds the new one.
** A declare that changes a type is refused if the type is in use as it was: by a
** system, a queued change, a holder, another module or a declare of before. Then
** each value is as it was. Else each value goes over, and the barrier at the end
** makes each change in the new layout: docs/extern/bridge_abi.h.md, find.
*/
constexpr uint32_t ORDERS_TRIES = 8;
constexpr uint32_t ORDERS_IDS = 3;
constexpr uint32_t ORDERS_STEPS = 9;
constexpr uint32_t ORDERS_MORE = 3;
constexpr uint32_t ORDERS_ITEMS = 2;
constexpr uint32_t ORDERS_ROOM = 5;
constexpr uint32_t ORDERS_HEAD = sizeof(bridge_items_t) / 4;
constexpr uint32_t ORDERS_WORDS = 16;
constexpr uint32_t ORDERS_CHANGES = 16;
constexpr uint32_t ORDERS_WAYS = 6;
constexpr uint32_t ORDERS_NONE = UINT32_MAX;
constexpr uint32_t ORDERS_VALUE = 77 * 0x01010101u;
constexpr uint32_t ORDERS_ITEM = 0xA5A5A5A5;
constexpr uint32_t ORDERS_QUEUE = 640;

enum orders_type : uint32_t { O_ROW, O_LIST, O_SINGLE, O_MESSAGE, O_HOLD,
    O_TYPES };
enum orders_peer : uint32_t { P_NONE, P_STAYS, P_JOINS, P_KINDS };

static const char *const NAMES[O_TYPES] = { "pa:Row", "pa:List", "pa:Single",
    "pa:Message", "pa:Hold" };
static const char *const STORAGES[] = { "", "a table", "a sparse set",
    "a toggle", "direct-indexed", "a singleton", "a message" };
static const char ME[] = "pa:one@0.1.0";
static const char PEER[] = "pb:two@0.1.0";

typedef struct {
    enum bridge_storage storage;
    uint32_t more;
} orders_form_t;

/*
** What the new instance did with a type: its slot, whether its record is new,
** and what names the record: the first system, by its name, or a queued change.
*/
typedef struct {
    orders_form_t is;
    uint32_t words;
    uint32_t slot;
    bool fresh;
    bool relaid;
    bool declared;
    char system;
    bool queued;
} orders_type_t;

typedef struct {
    bool has;
    uint32_t first;
    uint32_t count;
    uint32_t item[ORDERS_ROOM];
} orders_value_t;

typedef struct {
    uint64_t id;
    bool dead;
    orders_value_t v[O_TYPES];
} orders_entity_t;

typedef struct {
    enum bridge_change_kind kind;
    enum orders_type type;
    uint32_t who;
    uint32_t slot;
    uint32_t bytes;
    uint32_t count;
} orders_change_t;

typedef struct {
    plan_world_t w;
    enum orders_peer peer;
    enum orders_type seen;
    orders_entity_t e[ORDERS_IDS];
    orders_type_t was[O_TYPES];
    orders_type_t t[O_TYPES];
    orders_form_t to[O_TYPES];
    orders_change_t c[ORDERS_CHANGES];
    uint32_t changes;
    uint32_t shown;
    uint32_t size;
    uint32_t room;
    uint32_t shows[ORDERS_CHANGES * ORDERS_STEPS];
    uint32_t slots;
    uint32_t systems;
    char want[2][120];
    uint32_t ways[ORDERS_WAYS];
} orders_t;

static uint32_t count_words(const orders_t *x, enum orders_type k,
    uint32_t more)
{
    return (more + (k == O_LIST ? ORDERS_HEAD + ORDERS_ITEMS
        : k == O_HOLD ? x->t[O_ROW].words : 1));
}

static void state_type(plan_t *p, enum orders_type k, orders_form_t f,
    uint32_t words)
{
    char more[64] = "";
    int len = 0;

    for (uint32_t i = 0; i < f.more; i++)
        len += snprintf(more + len, sizeof(more) - (size_t)len,
            " uint32_t m%u;", i);
    plan_add(p, "t 1 %u %u 4 %s { %s%s }", f.storage, 4 * words, NAMES[k],
        k == O_LIST ? "struct { bridge_items_t head; uint32_t items[2]; } v;"
        : k == O_HOLD ? "Row h;" : "uint32_t v;", more);
}

/* The first refusal ends the reload, so the ones after it do not count. */
static void refuse(orders_t *x, const char *first, const char *second)
{
    if (x->want[0][0])
        return;
    (void)snprintf(x->want[0], sizeof(x->want[0]), "%s", first);
    (void)snprintf(x->want[1], sizeof(x->want[1]), "%s", second);
}

/* The refusal of a declare that changes the type, or no text. */
static void judge_declare(orders_t *x, enum orders_type k, orders_form_t f,
    bool lays)
{
    const orders_type_t *t = &x->t[k];
    const bool rival = x->peer == P_STAYS && x->seen == k;
    char text[120];
    char who[16];

    (void)snprintf(who, sizeof(who), "'s%c' found it", t->system);
    if (t->declared || rival) {
        (void)snprintf(text, sizeof(text), lays ? "type '%s' has another "
            "component layout here: fingerprint" : "type '%s' is stated as %s "
            "here, and it was declared as", NAMES[k], STORAGES[f.storage]);
        refuse(x, text, rival ? "It is also used by 'pb:two@0.1.0'" : "");
        return;
    }
    if (lays && k == O_ROW && (x->t[O_HOLD].declared
        || (x->peer == P_STAYS && x->seen == O_HOLD)))
        refuse(x, "type 'pa:Row' has another component layout here, and "
            "'pa:Hold', which module '", "uses, has a field of it");
    (void)snprintf(text, sizeof(text), "type '%s' is declared another way than "
        "%s", NAMES[k], t->system ? who : "a change of it that is queued");
    if (t->system || t->queued)
        refuse(x, text, "");
}

static void take_slot(orders_t *x, enum orders_type k)
{
    if (x->t[k].slot == ORDERS_NONE)
        x->t[k].slot = x->slots++;
}

static void declare(orders_t *x, plan_t *p, enum orders_type k,
    orders_form_t f)
{
    orders_type_t *t = &x->t[k];
    const uint32_t words = count_words(x, k, f.more);
    const bool lays = f.more != t->is.more
        || (k == O_HOLD && x->t[O_ROW].relaid && !t->fresh);

    state_type(p, k, f, words);
    if (lays || f.storage != t->is.storage) {
        judge_declare(x, k, f, lays);
        x->ways[0] += !x->want[0][0] && t->slot != ORDERS_NONE;
        t->fresh = true;
        t->relaid = lays;
        t->is = f;
        t->words = words;
    }
    take_slot(x, k);
    t->declared = true;
}

static void find(orders_t *x, plan_t *p, enum orders_type k)
{
    plan_add(p, "f %s 0", NAMES[k]);
    x->ways[1] += k == O_HOLD && x->t[O_ROW].relaid && !x->t[k].fresh;
    take_slot(x, k);
}

/* A system states the type among its changes. No phase runs it. */
static void add_system(orders_t *x, plan_t *p, enum orders_type k)
{
    if (x->systems == 2)
        return;
    plan_add(p, "b 0 s%c update 0 %u 1 0 %u", (char)('a' + x->systems),
        x->t[k].slot, x->systems);
    if (!x->t[k].system)
        x->t[k].system = (char)('a' + x->systems);
    x->systems++;
}

/* A list hands its items over behind the value, each part at 8 bytes. */
static uint32_t count_bytes(const orders_type_t *t, const orders_change_t *c)
{
    if (c->kind == BRIDGE_CHANGE_CLONE)
        return (16);
    if (c->kind == BRIDGE_CHANGE_RESIZE)
        return (8);
    if (c->kind != BRIDGE_CHANGE_ATTACH && c->kind != BRIDGE_CHANGE_SEND)
        return (0);
    if (c->type != O_LIST)
        return (4 * t->words);
    return (8 * ((t->words + 1) / 2 + (c->count + 1) / 2));
}

/*
** 1 change of an entity of before. A value has 77 in a type of 4 bytes, and is 0
** in each larger one. A list has up to 5 items.
*/
static void change(orders_t *x, plan_t *p, enum orders_type k,
    rules_rng_t *r)
{
    const orders_type_t *t = &x->t[k];
    const uint32_t who = rules_below(r, ORDERS_IDS);
    const uint32_t id = k == O_SINGLE ? 0 : 3 + who;
    const uint32_t way = rules_below(r, 8);
    const uint32_t count = rules_below(r, ORDERS_ROOM + 1);
    orders_change_t c = { .type = k, .who = who, .slot = t->slot,
        .count = k == O_LIST ? count : 0 };

    if (k == O_MESSAGE) {
        c.kind = BRIDGE_CHANGE_SEND;
        plan_add(p, "e 6 %u 0 %u 0 -", t->slot, 4 * t->words);
    } else if (way == 0) {
        c.kind = BRIDGE_CHANGE_DESTROY;
        plan_add(p, "e 9 0 %u 0 0 -", 3 + who);
    } else if (way == 1) {
        c.kind = BRIDGE_CHANGE_CLONE;
        plan_add(p, "e 4 0 %u 8 1 -", 3 + who);
    } else if (way <= 3) {
        c.kind = BRIDGE_CHANGE_DETACH;
        plan_add(p, "e 8 %u %u 0 0 -", t->slot, id);
    } else if (way == 4 && k == O_LIST) {
        c.kind = BRIDGE_CHANGE_RESIZE;
        plan_add(p, "e 5 %u %u 0 %u -", t->slot, id, count);
    } else {
        c.kind = BRIDGE_CHANGE_ATTACH;
        plan_add(p, "e 7 %u %u %u %u -", t->slot, id, 4 * t->words,
            c.count);
    }
    c.bytes = count_bytes(t, &c);
    x->t[k].queued = x->t[k].queued || (c.kind != BRIDGE_CHANGE_DESTROY
        && c.kind != BRIDGE_CHANGE_CLONE);
    x->ways[2] += t->fresh;
    x->c[x->changes++] = c;
}

/*
** What the entry queued shows of each change so far: planned_call_raw.c. A room
** of exactly these bytes holds them, and one of 8 less holds none.
*/
static void show(orders_t *x, plan_t *p, rules_rng_t *r)
{
    const uint32_t way = rules_below(r, 3);
    uint32_t room = 0;

    for (uint32_t i = 0; i < x->changes; i++)
        room += BRIDGE_CHANGE_BYTES(x->c[i].bytes);
    room -= way == 1 && room ? 8 : 0;
    plan_add(p, "e 2 0 0 %u 0 -", way == 2 ? ORDERS_QUEUE : room);
    if (way == 1)
        return;
    for (uint32_t i = 0; i < x->changes; i++) {
        const orders_change_t *c = &x->c[i];
        const bool typed = c->kind != BRIDGE_CHANGE_DESTROY
            && c->kind != BRIDGE_CHANGE_CLONE;
        const bool named = c->kind != BRIDGE_CHANGE_CLONE
            && c->type != O_MESSAGE && (c->type != O_SINGLE || !typed);

        x->shows[x->shown++] = (uint32_t)c->kind + 10 * named + (typed
            ? 100 * (c->slot + 1) : 0) + 10000 * (typed && c->bytes == 4);
        x->shows[x->shown++] = c->bytes;
    }
}

/* The next form of a type. A singleton and a message stay what they are. */
static orders_form_t draw_form(const orders_t *x, enum orders_type k,
    rules_rng_t *r)
{
    orders_form_t f = x->was[k].is;

    if (f.more < ORDERS_MORE)
        f.more += !rules_below(r, 4);
    if (k != O_SINGLE && k != O_MESSAGE && !rules_below(r, 4))
        f.storage = 1 + rules_below(r, 4);
    return (f);
}

static void step(orders_t *x, plan_t *p, rules_rng_t *r)
{
    const enum orders_type k = rules_below(r, O_TYPES);
    const uint32_t way = rules_below(r, 8);

    if (way < 3)
        declare(x, p, k, rules_below(r, 5) ? x->to[k] : draw_form(x, k, r));
    else if (way == 3)
        show(x, p, r);
    else if (x->t[k].slot == ORDERS_NONE)
        find(x, p, k);
    else if (way == 4)
        add_system(x, p, k);
    else
        change(x, p, k, r);
}

/*
** The first call describes a type of before, in a room near its size, or a name
** that is no type: the start of one, one with more after it, or with a zero byte.
** With no name, it describes the type at a place of the order by name.
** The second one looks for such a name, or for a type that the module may not read.
*/
static void look(orders_t *x, plan_t *p, rules_rng_t *r)
{
    static const char *const NONE[4] = { "pa:Ro", "pa:Rows", "pa:Row~",
        "pb:Own" };
    static const enum orders_type SORTED[O_TYPES] = { O_HOLD, O_LIST,
        O_MESSAGE, O_ROW, O_SINGLE };
    const uint32_t at = rules_below(r, 2 * O_TYPES);
    const char *name = at < O_TYPES ? NAMES[SORTED[at]] : rules_below(r, 3) ? NAMES[rules_below(r, O_TYPES)]
        : NONE[rules_below(r, 3)];

    plan_add(p, "e 3 0 0 0 0 %s", NONE[rules_below(r, 4)]);
    x->size = (uint32_t)bridge_describe(x->w.h.w, name, 0,
        (bridge_buffer_t){});
    x->room = (x->size ? x->size : 16) + 8 - 8 * rules_below(r, 3);
    plan_add(p, "e 0 0 0 %u %u %s", x->room, at < O_TYPES ? at : 0,
        at < O_TYPES ? "" : name);
}

/* A plan of drawn calls. Each type that they do not declare comes last. */
static void draw_plan(orders_t *x, plan_t *p, rules_rng_t *r)
{
    const uint32_t steps = rules_below(r, ORDERS_STEPS + 1);

    memcpy(x->t, x->was, sizeof(x->t));
    x->changes = 0;
    x->shown = 0;
    x->slots = 0;
    x->systems = 0;
    x->want[0][0] = '\0';
    for (uint32_t k = 0; k < O_TYPES; k++)
        x->to[k] = draw_form(x, k, r);
    plan_add(p, "i %u,%u,%u,%u,%u,%u", (uint32_t)(x->e[0].id >> 32),
        (uint32_t)x->e[0].id, (uint32_t)(x->e[1].id >> 32),
        (uint32_t)x->e[1].id, (uint32_t)(x->e[2].id >> 32),
        (uint32_t)x->e[2].id);
    look(x, p, r);
    for (uint32_t i = 0; i < steps; i++)
        step(x, p, r);
    for (uint32_t k = 0; k < O_TYPES; k++)
        if (!x->t[k].declared)
            declare(x, p, k, x->to[k]);
    show(x, p, r);
}

/* What the barrier makes of a change, in the order of the queue. */
static void apply(orders_t *x, const orders_change_t *c)
{
    orders_entity_t *e = &x->e[c->who];
    orders_value_t *v = &(c->type == O_SINGLE ? x->e : e)->v[c->type];
    const bool lives = !e->dead || c->type == O_SINGLE;

    if (c->kind == BRIDGE_CHANGE_DESTROY)
        e->dead = true;
    else if (c->kind == BRIDGE_CHANGE_DETACH)
        v->has = false;
    else if (c->kind == BRIDGE_CHANGE_ATTACH && lives) {
        *v = (orders_value_t){ .has = true, .count = c->count,
            .first = c->bytes == 4 ? ORDERS_VALUE : 0 };
        for (uint32_t i = 0; i < c->count; i++)
            v->item[i] = ORDERS_ITEM;
    } else if (c->kind == BRIDGE_CHANGE_RESIZE && v->count > c->count)
        v->count = c->count;
}

static bool judge_shown(const orders_t *x, rules_try_t *t)
{
    const plan_record_t *first = plan_heard.r;
    const plan_record_t *end = first + plan_heard.count;
    uint32_t n = 0;
    bool ok = true;

    while (first < end && strcmp(first->text, "sought"))
        first++;
    if (first == end)
        return (kept_fail(t, "a module does not say what find gives"));
    if (first->arg[0] != BRIDGE_NO_SLOT)
        return (kept_fail(t, "find gives the slot %u for a name that the "
            "module has not", first->arg[0]));
    while (first < end && strcmp(first->text, "gave"))
        first++;
    if (first == end)
        return (kept_fail(t, "a module does not say what describe gives"));
    if (first->arg[0] != x->size
        || first->arg[1] != (x->size && x->room >= x->size))
        return (kept_fail(t, "describe gives %u and writes %u in a room of %u, "
            "for %u", first->arg[0], first->arg[1], x->room, x->size));
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (strcmp(plan_heard.r[i].text, "shown"))
            continue;
        ok = ok && n < x->shown && plan_heard.r[i].arg[0] == x->shows[n]
            && plan_heard.r[i].arg[1] == x->shows[n + 1];
        n += 2;
    }
    return ((ok && n == x->shown) || kept_fail(t, "queued shows %u of %u "
        "changes, or another one", n / 2, x->shown / 2));
}

static bool judge_value(const orders_t *x, const orders_entity_t *e,
    enum orders_type k, uint32_t type)
{
    const orders_value_t *v = &e->v[k];
    const uint64_t id = k == O_SINGLE ? 0 : e->id;
    const bool has = v->has && (!e->dead || k == O_SINGLE);
    uint32_t got[ORDERS_WORDS] = {};
    uint32_t want[ORDERS_WORDS] = { v->first };
    const void *at = nullptr;
    const int is = bridge_read_value(x->w.h.w, id, type, (bridge_buffer_t){
        got, sizeof(got) });

    if (is != 1 || !has)
        return (is != 1 && !has);
    if (k != O_LIST)
        return (!memcmp(got, want, 4 * x->was[k].words));
    return (bridge_read_list(x->w.h.w, (bridge_list_ref_t){ id, type, 0 }, &at,
        nullptr) == v->count && (!v->count || !memcmp(at, v->item, 4
        * v->count)));
}

/* Each type is in its storage layout, and each entity has its values. */
static bool judge(const orders_t *x, rules_try_t *t)
{
    alignas(8) uint8_t room[1024];
    const bridge_description_t *d = (const void *)room;

    for (uint32_t k = 0; k < O_TYPES; k++) {
        const uint32_t type = plan_find_type(x->w.h.w, NAMES[k]);

        if (type == UINT32_MAX || bridge_describe(x->w.h.w, nullptr, type,
            (bridge_buffer_t){ room, sizeof(room) }) < 1
            || d->declaration.storage != x->was[k].is.storage
            || d->declaration.size != 4 * x->was[k].words)
            return (kept_fail(t, "%s is not as the last reload declares it",
                NAMES[k]));
        for (uint32_t i = 0; k != O_MESSAGE && i < (k == O_SINGLE ? 1
            : ORDERS_IDS); i++)
            if (!judge_value(x, &x->e[i], k, type))
                return (kept_fail(t, "entity %u has another %s", i,
                    NAMES[k]));
    }
    return (true);
}

static int reload(orders_t *x, const plan_t *p, rules_rng_t *r)
{
    static const char *const GRANTS[O_TYPES] = { "pa:Row", "pa:List",
        "pa:Single", "pa:Message", "pa:Hold" };
    static plan_t both[2];
    plan_module_t m[2] = { { .identity = ME, .file = "planned",
        .reload = true, .guarded = true }, { .identity = PEER,
        .file = "planned-two", .grants = GRANTS, .grant_count = O_TYPES,
        .reload = true, .guarded = true } };
    const orders_type_t *seen = &x->t[x->seen];

    if (x->peer != P_JOINS)
        return (plan_load(&x->w, p, m));
    both[0] = *p;
    both[1] = (plan_t){};
    plan_add(&both[1], "f %s 0", NAMES[x->seen]);
    plan_add(&both[1], "t 1 1 4 4 pb:Own { uint32_t v; }");
    if (x->seen == O_ROW && rules_below(r, 2))
        plan_add(&both[1], "e 7 0 1 %u 0 -", 4 * seen->words);
    return (plan_reload(&x->w, both, m, 2));
}

static bool try_reload(orders_t *x, rules_rng_t *r, rules_try_t *t)
{
    static plan_t p;
    int got;

    p = (plan_t){};
    draw_plan(x, &p, r);
    plan_forget();
    got = reload(x, &p, r);
    if (!got != !x->want[0][0] || (got && (!plan_said(x->want[0])
        || !plan_said(x->want[1]))))
        return (kept_fail(t, "a reload gives %d and not \"%s\": %s", got,
            x->want[0], plan_heard.error));
    x->ways[3] += got && strstr(x->want[0], "that is queued");
    x->ways[4] += got && strstr(x->want[0], "found it");
    x->ways[5] += !got && x->changes && x->peer == P_JOINS;
    if (!got) {
        for (uint32_t i = 0; i < x->changes; i++)
            apply(x, &x->c[i]);
        for (uint32_t k = 0; k < O_TYPES; k++)
            x->was[k] = (orders_type_t){ .is = x->t[k].is,
                .words = x->t[k].words, .slot = ORDERS_NONE };
        if (!judge_shown(x, t))
            return (false);
    }
    return (judge(x, t) && kept_carry(&x->w, &x->w, -1, t));
}

/* Each entity gets each type but the message, with a drawn first word. */
static bool give(orders_t *x, rules_rng_t *r)
{
    static const uint32_t zero[ORDERS_WORDS];
    uint64_t ids[ORDERS_IDS];
    bool ok = !bridge_spawn(x->w.h.w, ME, ids, ORDERS_IDS);

    for (uint32_t i = 0; ok && i < ORDERS_IDS; i++) {
        x->e[i] = (orders_entity_t){ .id = ids[i] };
        for (uint32_t k = 0; ok && k < O_TYPES; k++) {
            const uint32_t v = k == O_LIST ? 0 : rules_below(r, UINT32_MAX);
            const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(
                x->w.h.w, NAMES[k]), k == O_SINGLE ? 0 : ids[i], k == O_LIST
                ? zero : &v };

            if (k == O_MESSAGE || (k == O_SINGLE && i))
                continue;
            x->e[i].v[k] = (orders_value_t){ .has = true, .first = v };
            ok = !bridge_write(x->w.h.w, ME, &e, 1);
        }
    }
    return (ok);
}

static bool start(orders_t *x, rules_rng_t *r)
{
    static const char *const GRANTS[O_TYPES] = { "pa:Row", "pa:List",
        "pa:Single", "pa:Message", "pa:Hold" };
    const plan_module_t me = { .identity = ME, .file = "planned",
        .guarded = true };
    const plan_module_t peer = { .identity = PEER, .file = "planned-two",
        .grants = GRANTS, .grant_count = O_TYPES, .guarded = true };
    plan_t p = {};
    plan_t two = {};

    for (uint32_t k = 0; k < O_TYPES; k++) {
        orders_type_t *t = &x->t[k];

        *t = (orders_type_t){ .slot = ORDERS_NONE, .is = { .storage
            = k == O_SINGLE ? BRIDGE_SINGLETON : k == O_MESSAGE
            ? BRIDGE_MESSAGE : 1 + rules_below(r, 4) } };
        t->words = count_words(x, k, 0);
        state_type(&p, k, t->is, t->words);
    }
    memcpy(x->was, x->t, sizeof(x->was));
    plan_add(&two, "f %s 0", NAMES[x->seen]);
    plan_add(&two, "t 1 1 4 4 pb:Own { uint32_t v; }");
    return (!plan_open(&x->w) && !plan_load(&x->w, &p, &me) && (!x->peer
        || !plan_load(&x->w, &two, &peer)) && give(x, r));
}

bool rules_orders(rules_try_t *t)
{
    static const char *const WAYS[ORDERS_WAYS] = { "a declare in another way "
        "of a type that was found", "a find of a holder that is not declared "
        "again yet", "a change of a type that the reload changed",
        "a refusal by a queued change", "a refusal by a system",
        "a change in a group" };
    static uint32_t ways[ORDERS_WAYS];
    static orders_t x;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 223 };
    bool ok;

    x = (orders_t){ .w = { .wide = true, .roomy = true },
        .peer = t->seed % P_KINDS, .seen = rules_below(&r, O_TYPES) };
    inputs_meet(false);
    ok = start(&x, &r) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < ORDERS_TRIES; i++)
        ok = try_reload(&x, &r, t);
    for (uint32_t i = 0; i < ORDERS_WAYS; i++) {
        ways[i] += x.ways[i];
        rules_need(WAYS[i], ways[i]);
    }
    plan_close(&x.w);
    return (ok);
}
