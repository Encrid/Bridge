/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** A module states a type with a number at a limit in 1 of its fields, or
** none. The model lists what is wrong with it, by *A declaration* of
** docs/extern/bridge_abi.h.md. A type with no fault loads, and the world
** describes it as it was stated. Each other one is refused by the text of
** one of its faults, and the world has no type of it.
*/
constexpr uint32_t NAMED_TRIES = 48;
constexpr uint32_t NAMED_FAULTS = 6;
constexpr uint32_t NAMED_MOST = 127;

/* What a type of the table holds, for the storages and budgets it needs. */
enum named_holds { HOLDS_NOTHING, HOLDS_KEEP, HOLDS_CLEAR, HOLDS_CASCADE,
    HOLDS_LIST, HOLDS_NEST };

typedef struct {
    const char *desc;
    enum bridge_kind kind;
    uint32_t size;
    uint32_t align;
    enum named_holds holds;
} named_type_t;

static const named_type_t TYPES[] = {
    { "", BRIDGE_TAG, 0, 1, HOLDS_NOTHING },
    { "{ uint32_t v; }", BRIDGE_STRUCT, 4, 4, HOLDS_NOTHING },
    { "{ uint8_t a; uint64_t b; }", BRIDGE_STRUCT, 16, 8, HOLDS_NOTHING },
    { "{ bridge_ref_keep_t a; }", BRIDGE_STRUCT, 8, 8, HOLDS_KEEP },
    { "{ bridge_ref_clear_t a[2]; }", BRIDGE_STRUCT, 16, 8, HOLDS_CLEAR },
    { "{ uint8_t p; bridge_ref_cascade_t a; }", BRIDGE_STRUCT, 16, 8,
        HOLDS_CASCADE },
    { "{ bridge_text_t name; }", BRIDGE_STRUCT, 8, 4, HOLDS_LIST },
    { "{ struct { bridge_items_t head; Holder items[2]; } a; }",
        BRIDGE_STRUCT, 24, 8, HOLDS_NEST },
    { "uint8_t { A, B = 200 }", BRIDGE_ENUM, 1, 1, HOLDS_NOTHING },
    { "uint16_t { A = 1, B = 32768 }", BRIDGE_BITMASK, 2, 2,
        HOLDS_NOTHING }
};
constexpr uint32_t NAMED_TYPES = sizeof(TYPES) / sizeof(*TYPES);

typedef struct {
    uint32_t kind;
    uint32_t on_unload;
    uint32_t storage;
    uint32_t on_destroy;
    uint32_t on_clone;
    uint32_t size;
    uint32_t align;
    uint32_t zero;
    char name[160];
    const named_type_t *t;
    bool granted;
    char says[NAMED_FAULTS][320];
    uint32_t count;
} named_t;

/* The budgets of a world that are none. */
typedef struct {
    bool references;
    bool heap;
    bool messages;
} named_none_t;

static void lay_budget(host_t *h, void *ud)
{
    const named_none_t *none = ud;

    h->cfg.budget.sparse_sets = 4;
    h->cfg.budget.direct_indexed = 4;
    h->cfg.budget.references = none->references ? BRIDGE_NONE : 64;
    h->cfg.budget.heap = none->heap ? BRIDGE_NONE : 1 << 16;
    h->cfg.budget.messages = none->messages ? BRIDGE_NONE : 4096;
}

static void say(named_t *x, const char *format, ...)
{
    va_list args;

    if (x->count == NAMED_FAULTS)
        return;
    va_start(args, format);
    vsnprintf(x->says[x->count++], sizeof(x->says[0]), format, args);
    va_end(args);
}

/* A name of its namespace, of another one, of none, or at a length limit. */
static void draw_name(named_t *x, rules_rng_t *r)
{
    static const char *const NAMES[7] = { "pa:X", "pa:X", "pb:Free",
        "pb:Seen", "pb:Shut", "X", "pab:Shut" };
    const uint32_t which = rules_below(r, 11);
    uint32_t len = 0;

    if (which < 7)
        snprintf(x->name, sizeof(x->name), "%s", NAMES[which]);
    else
        len = which == 7 ? NAMED_MOST : which == 8 ? NAMED_MOST + 1
            + rules_below(r, 20) : 4 + rules_below(r, 100);
    if (len) {
        memset(x->name, 'n', len);
        memcpy(x->name, "pa:", 3);
        x->name[len] = '\0';
    }
    if (which == 10)
        snprintf(x->name, sizeof(x->name), "-");
    if (which == 9)
        x->zero = 1 + rules_below(r, len);
    x->granted = strstr(x->name, ":Shut") == nullptr;
}

/* A number of the enum, or 0, or 1 past the last one, or a large one. */
static uint32_t draw_item(rules_rng_t *r, uint32_t most)
{
    const uint32_t spoilt[3] = { 0, most + 1, 255 };

    return (rules_below(r, 16) ? 1 + rules_below(r, most)
        : spoilt[rules_below(r, 3)]);
}

/* A list of Holder needs that type in the namespace of the name. */
static void draw(named_t *x, rules_rng_t *r)
{
    *x = (named_t){ .t = &TYPES[rules_below(r, NAMED_TYPES)] };
    draw_name(x, r);
    if (x->t->holds == HOLDS_NEST && strncmp(x->name, "pa:", 3))
        x->t = &TYPES[1];
    x->kind = rules_below(r, 16) ? x->t->kind : 5 * rules_below(r, 2);
    x->on_unload = draw_item(r, 3);
    x->storage = draw_item(r, 6);
    x->on_destroy = draw_item(r, 2);
    x->on_clone = draw_item(r, 2);
    x->size = x->t->size + (rules_below(r, 16) == 0);
    x->align = x->t->align;
    if (x->t->size && rules_below(r, 16) == 0)
        x->align *= 2;
}

static void judge_item(named_t *x, const char *name, const char *is,
    uint32_t v, uint32_t most, const char *list)
{
    if (!v)
        say(x, "type '%s': %s is unset", name, is);
    else if (v > most)
        say(x, "type '%s': %s is %u, which is no value of enum %s", name,
            is, v, list);
}

/* The faults of the name. A type with one of them has no shown name. */
static bool judge_name(named_t *x)
{
    const uint32_t len = strcmp(x->name, "-") ? (uint32_t)strlen(x->name)
        : 0;

    if (!len || len > NAMED_MOST)
        say(x, "declare: its name has %u bytes, and a name has 1 to 127",
            len);
    else if (x->zero)
        say(x, "declare: its name has a zero byte");
    else if (!strchr(x->name, ':'))
        say(x, "type '%s' has no namespace", x->name);
    return (len && len <= NAMED_MOST && !x->zero && strchr(x->name, ':'));
}

static void judge_held(named_t *x, const named_none_t *none)
{
    const enum named_holds h = x->t->holds;
    const bool refs = h == HOLDS_CLEAR || h == HOLDS_CASCADE;

    if (refs && none->references)
        say(x, "type '%s' holds a reference that clears or cascades, and "
            "[budget] references is none", x->name);
    if (h == HOLDS_CASCADE && x->storage == BRIDGE_SINGLETON)
        say(x, "type '%s' is a singleton, which is never destroyed, so it "
            "holds no reference that cascades", x->name);
    if (h >= HOLDS_LIST && none->heap)
        say(x, "type '%s' holds a list or a string, and [budget] heap is "
            "none", x->name);
    if (h == HOLDS_NEST)
        say(x, "type '%s' holds a list whose items hold a string, a list or "
            "a reference", x->name);
    if (x->storage == BRIDGE_MESSAGE && none->messages)
        say(x, "type '%s' is a message, and [budget] messages is none",
            x->name);
    if (x->storage == BRIDGE_MESSAGE && (refs || h >= HOLDS_LIST))
        say(x, "type '%s' is a message, and holds a list, a string or a "
            "reference that clears or cascades", x->name);
}

static void judge(named_t *x, const named_none_t *none)
{
    if (!x->t->desc[0] && x->kind != BRIDGE_TAG)
        say(x, "declare: a name or a descriptor lies outside the scratch "
            "arena");
    if (!judge_name(x))
        return;
    judge_item(x, x->name, "its kind", x->kind, BRIDGE_TAG, "bridge_kind");
    judge_item(x, x->name, "on_unload", x->on_unload, BRIDGE_DELETE,
        "bridge_on_unload");
    judge_item(x, x->name, "its storage layout", x->storage, BRIDGE_MESSAGE,
        "bridge_storage");
    judge_item(x, x->name, "on_destroy", x->on_destroy,
        BRIDGE_ON_DESTROY_KEEP, "bridge_on_destroy");
    judge_item(x, x->name, "on_clone", x->on_clone, BRIDGE_ON_CLONE_SKIP,
        "bridge_on_clone");
    if (!x->granted)
        say(x, "it may not declare '%s': that is another namespace's, and no "
            "grant names it", x->name);
    if (x->storage == BRIDGE_SINGLETON
        && x->on_destroy == BRIDGE_ON_DESTROY_KEEP)
        say(x, "type '%s' is a singleton, and a singleton states "
            "BRIDGE_ON_DESTROY_REMOVE", x->name);
    if (x->t->kind == BRIDGE_TAG && x->size)
        say(x, "type '%s' is a tag, and a tag has no bytes and no "
            "descriptor", x->name);
    else if (x->size != x->t->size || x->align != x->t->align)
        say(x, "type '%s' is %u bytes aligned to %u in the module and %u "
            "aligned to %u by its descriptor", x->name, x->size, x->align,
            x->t->size, x->t->align);
    judge_held(x, none);
}

/* The world describes the type as the module stated it. */
static bool judge_described(const plan_world_t *w, const named_t *x,
    rules_try_t *t)
{
    alignas(8) uint8_t room[4096];
    const bridge_description_t *d = (const void *)room;
    const bridge_declared_t *is = &d->declaration;
    const int64_t len = bridge_describe(w->h.w, x->name, 0,
        (bridge_buffer_t){ room, sizeof(room) });

    if (len <= 0 || is->kind != x->kind || is->storage != x->storage
        || is->on_destroy != x->on_destroy || is->size != x->size
        || (x->size && is->align != x->align)
        || is->name_len != strlen(x->name) || memcmp(room + is->name,
            x->name, is->name_len) || is->desc_len != strlen(x->t->desc)
        || memcmp(room + is->desc, x->t->desc, is->desc_len))
        return (kept_fail(t, "the world describes '%s' in another way",
            x->name));
    return (true);
}

static bool try_one(plan_world_t *w, named_t *x, const named_none_t *none,
    rules_try_t *t)
{
    static const char *const READS[1] = { "pb:Seen" };
    static const char *const WRITES[1] = { "pb:Free" };
    const plan_module_t m = { .identity = "pa:one@0.1.0",
        .file = "planned", .reads = READS, .read_count = 1,
        .grants = WRITES, .grant_count = 1 };
    const int types = bridge_count_types(w->h.w);
    plan_t p = {};
    bool said = false;
    bool ok;
    int refused;

    judge(x, none);
    if (x->t->holds == HOLDS_NEST)
        plan_add(&p, "t 1 1 8 8 pa:Holder { bridge_ref_keep_t to; }");
    plan_add(&p, "d %u %u %u %u %u %u %u %u %s %s", x->kind, x->on_unload,
        x->storage, x->on_destroy, x->on_clone, x->size, x->align, x->zero,
        x->name, x->t->desc);
    plan_forget();
    refused = plan_load(w, &p, &m);
    for (uint32_t i = 0; i < x->count; i++)
        said = said || plan_said(x->says[i]);
    ok = x->count ? refused && said : !refused;
    if (!ok)
        return (kept_fail(t, "\"%s\" %s: %s; and the model has %u faults: "
            "%s", p.lines[p.count - 1], refused ? "is refused" : "loads",
            plan_heard.error, x->count, x->count ? x->says[0] : ""));
    ok = refused || judge_described(w, x, t);
    if (!refused)
        (void)bridge_unload(w->h.w, "pa:one@0.1.0");
    if (ok && bridge_count_types(w->h.w) != types)
        ok = kept_fail(t, "'%s' stays in the world", x->name);
    return (ok);
}

/*
** A module whose namespace begins as the other one has a type of the same bare
** name, which has another size. No field of the other one is of it.
*/
static int load_near(plan_world_t *w)
{
    const plan_module_t m = { .identity = "pab:near@0.1.0",
        .file = "planned-two" };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pab:Holder { uint32_t v; }");
    return (plan_load(w, &p, &m));
}

bool rules_named(rules_try_t *t)
{
    static named_t x;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 53 };
    named_none_t none = { rules_below(&r, 3) == 0, rules_below(&r, 3) == 0,
        rules_below(&r, 3) == 0 };
    plan_world_t w = { .set = lay_budget, .ud = &none };
    uint32_t took = 0;
    bool ok = (!plan_open(&w) && !load_near(&w)) || kept_fail(t, "no world: %s",
        plan_heard.error);

    for (uint32_t i = 0; ok && i < NAMED_TRIES; i++) {
        draw(&x, &r);
        ok = try_one(&w, &x, &none, t);
        took += !x.count;
    }
    plan_close(&w);
    printf("named: seed %llu: %u taken of %u\n",
        (unsigned long long)t->seed, took, NAMED_TRIES);
    return (ok);
}
