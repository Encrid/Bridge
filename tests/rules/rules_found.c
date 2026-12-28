/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_declare.h"
#include "rules_plan.h"

constexpr uint32_t FOUND_TYPES = 4;
constexpr uint32_t FOUND_IDS = 6;
constexpr uint32_t FOUND_IMAGES = 5;
constexpr uint32_t FOUND_OTHERS = 8;
constexpr uint32_t FOUND_MORE = 3;
constexpr uint32_t FOUND_ROOM = 160;
constexpr uint32_t FOUND_NAME = 80;

static const char FIRST[] = "pa:one@0.1.0";
static const char SECOND[] = "pb:two@0.1.0";
static const char THIRD[] = "pc:three@0.1.0";
static const char *const GRANTS[FOUND_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3" };

/*
** What a seed draws: the policy of each type in each module, the types that
** the second module finds first, the types of each entity, and the module
** that goes first.
*/
typedef struct {
    uint32_t policy[2][FOUND_TYPES];
    uint32_t found;
    uint32_t carried[FOUND_IDS];
    bool second_goes;
} found_trial_t;

static void draw(found_trial_t *x, rules_rng_t *r)
{
    for (uint32_t m = 0; m < 2; m++)
        for (uint32_t k = 0; k < FOUND_TYPES; k++)
            x->policy[m][k] = 1 + rules_below(r, 3);
    x->found = 1 + rules_below(r, (1u << FOUND_TYPES) - 1u);
    for (uint32_t i = 0; i < FOUND_IDS; i++)
        x->carried[i] = 1 + rules_below(r, (1u << FOUND_TYPES) - 1u);
    x->second_goes = rules_below(r, 2);
}

/*
** Loads module m, which declares each type, those of the mask first. So the
** order of its slots is the same if it finds the types of the mask before. A
** reload gives each type another layout, and 2 of them another storage. It
** has a system, which destroys the entities that it walks.
*/
static bool load(plan_world_t *w, const found_trial_t *x, uint32_t m,
    bool finds, bool again)
{
    plan_t p = {};
    plan_module_t s = { .identity = m ? SECOND : FIRST, .file = m
        ? "planned-two" : "planned", .grants = GRANTS,
        .grant_count = m ? FOUND_TYPES : 0, .reload = again };
    uint32_t k;

    for (k = 0; k < FOUND_TYPES; k++)
        if (finds && x->found >> k & 1)
            plan_add(&p, "f pa:T%u", k);
    for (uint32_t i = 0; i < 2 * FOUND_TYPES; i++) {
        k = i % FOUND_TYPES;
        if ((x->found >> k & 1) == i / FOUND_TYPES)
            continue;
        plan_add(&p, "p %u", x->policy[m][k]);
        plan_add(&p, again ? "t 1 %u 8 4 pa:T%u { uint32_t v; uint32_t w; }"
            : "t 1 %u 4 4 pa:T%u { uint32_t v; }", 1 + again * k / 2, k);
    }
    if (again)
        plan_add(&p, "n 2");
    if (again)
        plan_add(&p, "s update 0.1.%u - -", BRIDGE_OPTIONAL);
    return (!plan_load(w, &p, &s));
}

/*
** The types of a third module take the places of the types that are gone, and
** the module that found one has no right to an entity that carries them.
*/
static bool take_places(plan_world_t *w)
{
    static const uint32_t zero;
    const plan_module_t s = { .identity = THIRD, .file = "planned-three" };
    bridge_edit_t e[FOUND_OTHERS];
    uint64_t ids[FOUND_OTHERS];
    uint32_t k = FOUND_OTHERS;
    char name[16];
    plan_t p = {};

    for (uint32_t i = 0; i < FOUND_OTHERS; i++)
        plan_add(&p, "t 1 1 4 4 pc:T%u { uint32_t v; }", i);
    if (plan_load(w, &p, &s) || bridge_spawn(w->h.w, THIRD, ids,
        FOUND_OTHERS))
        return (false);
    for (uint32_t i = 0; i < FOUND_OTHERS; i++) {
        (void)snprintf(name, sizeof(name), "pc:T%u", i);
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w->h.w,
            name), ids[i], &zero };
    }
    if (bridge_write(w->h.w, THIRD, e, k)
        || bridge_run_phase(w->h.w, "update") || !plan_heard.count)
        return (false);
    while (k && bridge_read_value(w->h.w, e[k - 1].id, e[k - 1].type,
        (bridge_buffer_t){}) == 1)
        k--;
    return (!k);
}

static bool carry(plan_world_t *w, const found_trial_t *x)
{
    static const uint32_t zero;
    uint64_t ids[FOUND_IDS];
    bridge_edit_t e[FOUND_IDS * FOUND_TYPES];
    uint32_t n = 0;

    if (bridge_spawn(w->h.w, FIRST, ids, FOUND_IDS))
        return (false);
    for (uint32_t i = 0; i < FOUND_IDS; i++)
        for (uint32_t k = 0; k < FOUND_TYPES; k++)
            if (x->carried[i] >> k & 1)
                e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                    plan_find_type(w->h.w, GRANTS[k]), ids[i], &zero };
    return (!bridge_write(w->h.w, FIRST, e, n));
}

/* Runs the trial, and keeps the image after each step. */
static bool run_world(const found_trial_t *x, bool finds,
    rules_bytes_t *image)
{
    static plan_world_t w;
    bool ok;

    w = (plan_world_t){ .wide = true };
    ok = !plan_open(&w) && load(&w, x, 0, false, false)
        && load(&w, x, 1, finds, false);
    if (ok)
        image[0] = rules_take(w.h.w, -1);
    ok = ok && carry(&w, x);
    if (ok)
        image[1] = rules_take(w.h.w, -1);
    ok = ok && !bridge_unload(w.h.w, x->second_goes ? SECOND : FIRST);
    if (ok)
        image[2] = rules_take(w.h.w, -1);
    ok = ok && load(&w, x, !x->second_goes, finds, true);
    if (ok)
        image[3] = rules_take(w.h.w, -1);
    ok = ok && take_places(&w) && !bridge_unload(w.h.w, x->second_goes
        ? FIRST : SECOND);
    if (ok)
        image[4] = rules_take(w.h.w, -1);
    plan_close(&w);
    return (ok);
}

static bool run_trial(const found_trial_t *x, rules_try_t *t)
{
    static const char *const WHEN[FOUND_IMAGES] = { "after the loads",
        "after the write", "after the first unload", "after the reload",
        "after both unloads" };
    rules_bytes_t image[2][FOUND_IMAGES] = {};
    bool ok = run_world(x, false, image[0]) && run_world(x, true, image[1]);

    if (!ok)
        snprintf(t->why, sizeof(t->why), "a step was refused: %s",
            plan_heard.error);
    for (uint32_t i = 0; ok && i < FOUND_IMAGES; i++)
        ok = rules_same(image[0][i], image[1][i], t, WHEN[i]);
    for (uint32_t i = 0; i < FOUND_IMAGES; i++) {
        free(image[0][i].at);
        free(image[1][i].at);
    }
    return (ok);
}

/*
** A system that found the type of the old instance makes the reload fail. With
** none, the system uses the other type or no type, and the reload is good.
*/
static bool try_used(rules_rng_t *r, bool none, rules_try_t *t)
{
    static plan_world_t w;
    static const char *const USES[5] = { "q 0 1 1 1 0,1,1,0",
        "q 0 1 1 1 0,1,2,0", "b 0 sa update 0 0 1 - 0",
        "q 0 1 1 2 1,1,1,0,0,1,1,0", "b 0 sa update 0 1,0 2 - 0" };
    static const char *const OTHER[3] = { "q 0 1 1 1 1,1,1,0",
        "b 0 sa update 1 1 1 - 0", "b 0 sa update 0 - 0 - 0" };
    const plan_module_t old = { .identity = FIRST, .file = "planned" };
    const plan_module_t new = { .identity = FIRST, .file = "planned",
        .reload = true };
    plan_t p = {};
    bool ok;

    w = (plan_world_t){};
    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    ok = !plan_open(&w) && !plan_load(&w, &p, &old);
    p = (plan_t){};
    plan_add(&p, "f pa:T0");
    plan_add(&p, "t 1 1 4 4 pa:T1 { uint32_t v; }");
    plan_add(&p, "%s", none ? OTHER[rules_below(r, 3)]
        : USES[rules_below(r, 5)]);
    plan_add(&p, "t 1 1 8 4 pa:T0 { uint32_t v; uint32_t w; }");
    ok = ok && !plan_load(&w, &p, &new) == none && (none || plan_said("type "
        "'pa:T0' is declared another way than 'sa' found it"));
    if (!ok)
        snprintf(t->why, sizeof(t->why), "a system uses the %s type: %s",
            none ? "other" : "old", plan_heard.error);
    plan_close(&w);
    return (ok);
}

/* A record ends with the text. */
static bool said_last(const char *text)
{
    const size_t n = strlen(text);
    bool said = false;
    size_t len;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        len = strlen(plan_heard.r[i].text);
        said = said || (len >= n && !strcmp(plan_heard.r[i].text + len - n,
            text));
    }
    return (said);
}

/*
** Loads 1 to 3 modules that declare the type, and writes the names of all. If
** the names are long, there are 3, and those of 2 fill the text.
*/
static bool load_others(plan_world_t *w, const plan_t *p, rules_rng_t *r,
    bool lengthy, char *text)
{
    static const char *const FILES[FOUND_MORE] = { "planned-two",
        "planned-three", "planned-four" };
    const uint32_t count = lengthy ? FOUND_MORE
        : 1 + rules_below(r, FOUND_MORE);
    size_t len = (size_t)snprintf(text, FOUND_ROOM,
        ". It is also declared by ");
    char name[FOUND_NAME];
    bool ok = true;
    size_t at;

    for (uint32_t i = 0; ok && i < count; i++) {
        const plan_module_t m = { .identity = name, .file = FILES[i],
            .grants = GRANTS, .grant_count = 1 };

        snprintf(name, sizeof(name), "p%c:n%0*u@0.1.0", (char)('b' + i),
            (lengthy ? 66 : 1) + (int)rules_below(r, lengthy ? 3 : 48), i);
        ok = !plan_load(w, p, &m);
        at = len < FOUND_ROOM ? len : FOUND_ROOM - 1;
        len = at + (size_t)snprintf(text + at, FOUND_ROOM - at, "%s'%s'",
            i ? ", " : "", name);
    }
    return (ok);
}

/*
** Other modules declare the type too. Or one has a type with a field of it,
** and the first one goes. Then a reload or a load of the first one that states
** another storage layout is refused. The refusal names the other modules only
** if they declare the type, in a text of 159 bytes at most.
*/
static bool try_storage(rules_rng_t *r, bool stays, bool lengthy,
    rules_try_t *t)
{
    static plan_world_t w;
    static const char *const IS[3] = { "a sparse set", "a toggle",
        "direct-indexed" };
    const uint32_t to = rules_below(r, 3);
    const plan_module_t one = { .identity = FIRST, .file = "planned" };
    const plan_module_t two = { .identity = SECOND, .file = "planned-two",
        .grants = GRANTS, .grant_count = 2 };
    const plan_module_t new = { .identity = FIRST, .file = "planned",
        .reload = stays };
    char others[FOUND_ROOM] = "";
    char text[PLAN_LINE];
    plan_t p = {};
    bool ok;

    w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    ok = !plan_open(&w) && !plan_load(&w, &p, &one);
    if (stays) {
        ok = ok && load_others(&w, &p, r, lengthy, others);
    } else {
        p = (plan_t){};
        plan_add(&p, "t 1 1 4 4 pa:T1 { T0 v; }");
        ok = ok && !plan_load(&w, &p, &two) && !bridge_unload(w.h.w, FIRST);
    }
    plan_forget();
    p = (plan_t){};
    plan_add(&p, "t 1 %u 4 4 pa:T0 { uint32_t v; }", BRIDGE_SPARSE_SET + to);
    (void)snprintf(text, sizeof(text), "type 'pa:T0' is stated as %s here, "
        "and it was declared as a table%s", IS[to], others);
    ok = ok && plan_load(&w, &p, &new) && said_last(text)
        && (stays || !plan_said("It is also declared by"));
    if (!ok)
        snprintf(t->why, sizeof(t->why), "no refusal \"%s\": %s", text,
            plan_heard.error);
    plan_close(&w);
    return (ok);
}

/* The published FNV-1a of 64 bits of a text, XOR the kind of a struct. */
static unsigned long long get_print(const char *text)
{
    return (rules_hash((rules_bytes_t){ (uint8_t *)text,
        (int64_t)strlen(text) }) ^ BRIDGE_STRUCT);
}

/*
** The record of a refused layout has the 2 fingerprints. 2 descriptors can
** have 1 fingerprint, and they are still 2 layouts:
** docs/extern/bridge_schema.h.md, *Layouts*. The first 2 are such a pair.
*/
static bool try_twins(uint32_t to, rules_rng_t *r, rules_try_t *t)
{
    static plan_world_t w;
    char other[PLAN_LINE];
    const char *const twins[3] = { "{ float v; uint8_t xeu32anwioudda; }",
        "{ uint32_t v; uint8_t utalqlo304pwja; }", other };
    const plan_module_t one = { .identity = FIRST, .file = "planned" };
    const plan_module_t two = { .identity = SECOND, .file = "planned-two",
        .grants = GRANTS, .grant_count = 2 };
    plan_t p = {};
    char text[PLAN_LINE];
    bool ok;

    w = (plan_world_t){};
    snprintf(other, sizeof(other), "{ uint32_t v%x; uint8_t w; }",
        rules_below(r, 1 << 20));
    snprintf(text, sizeof(text), "type 'pa:T0' has another component layout "
        "here: fingerprint %016llx, and it was declared with %016llx",
        get_print(twins[to]), get_print(twins[1]));
    plan_add(&p, "t 1 1 8 4 pa:T0 %s", twins[1]);
    ok = !plan_open(&w) && !plan_load(&w, &p, &one);
    p = (plan_t){};
    plan_add(&p, "t 1 1 8 4 pa:T0 %s", twins[to]);
    ok = ok && !plan_load(&w, &p, &two) == (to == 1) && (to == 1
        || plan_said(text)) && get_print(twins[0]) == get_print(twins[1]);
    if (!ok)
        snprintf(t->why, sizeof(t->why), "no record \"%s\": %s", text,
            plan_heard.error);
    plan_close(&w);
    return (ok);
}

/*
** A type that a module found and then declares is a type that it declares:
** docs/extern/bridge_abi.h.md, find. So a world whose module finds its types
** first is equal to its twin, whose module only declares them, after each
** load, write, reload and unload.
*/
bool rules_found(rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0x1f83d9abfb41bd6bull };
    found_trial_t x;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 3; i++)
        ok = try_twins(i, &r, t);

    for (uint32_t i = 0; ok && i < 6; i++) {
        draw(&x, &r);
        ok = run_trial(&x, t) && try_used(&r, false, t)
            && try_used(&r, true, t)
            && try_storage(&r, true, i == 0, t)
            && try_storage(&r, false, false, t);
    }
    return (ok);
}
