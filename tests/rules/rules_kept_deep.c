/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** The first module declares pb:D0. pb:D1 has a field or 2 of it, pb:D2 of
** pb:D1, and so on. The second module declares the first of these types, and
** the third one the others. Some modules go, and a type that a field of another
** one needs stays. Then a list with the first module changes pb:D0. It is
** refused if a module that is not in the list declares one of the others, at
** any depth: docs/extern/bridge_abi.h.md, *When a type changes*. A module of
** the list states each type again below its own ones that no module has, and a
** list that does not is refused too: no description of the world can then tell
** the old layout of pb:D0 that such a type has. A move
** of pb:D0 to another storage layout changes no layout, so none refuses it. Nor
** does a type that only the first module found, late. If a type at a depth of 2
** or more refuses it, a last module can declare pb:Near, which has a field of
** pb:D0: then the nearest one is named, and that is pb:Near.
*/
constexpr uint32_t DEEP_TYPES = 5;
constexpr uint32_t DEEP_MODULES = 3;
constexpr uint32_t DEEP_ROWS = 2;
constexpr uint32_t DEEP_WORDS = 64;

static const char *const ID[DEEP_MODULES] = { "pa:one@0.1.0", "pb:two@0.1.0",
    "pc:three@0.1.0" };
static const char *const FILES[DEEP_MODULES] = { "planned", "planned-two",
    "planned-three" };
static const char NEAR[] = "pd:four@0.1.0";
static const char *const NEAR_GRANTS[2] = { "pb:D0", "pb:Near" };
static const char *const NAMES[DEEP_TYPES] = { "pb:D0", "pb:D1", "pb:D2",
    "pb:D3", "pb:D4" };

enum deep_change { DEEP_MOVED, DEEP_WIDER, DEEP_TURNED, DEEP_POINTS };

static const struct {
    const char *text;
    uint32_t size;
    uint32_t align;
} LAID[4] = {
    { "uint32_t a; uint32_t b;", 8, 4 },
    { "uint32_t a; uint32_t b; uint32_t c;", 12, 4 },
    { "uint32_t b; uint32_t a;", 8, 4 },
    { "uint32_t a; uint32_t b; bridge_ref_clear_t c;", 16, 8 }
};

/*
** The types above pb:D0, how many of them the second module has, and which
** ones have 2 fields. Then what goes, what the list holds, and if the budget
** has no room for the references of pb:D0. The first module can state each
** type that no module has too, so 2 modules of the list declare it. If lacks is
** not 0, no module of the list states that one of these types again, so the
** types from it on would keep the old layout.
*/
typedef struct {
    uint32_t top;
    uint32_t split;
    bool two[DEEP_TYPES];
    bool gone[DEEP_MODULES];
    bool listed[DEEP_MODULES];
    bool late;
    bool full;
    bool again;
    bool near;
    uint32_t lacks;
    enum deep_change change;
    uint32_t value[DEEP_ROWS][2];
    uint64_t ids[DEEP_ROWS];
} deep_t;

static void set_budget(host_t *h, void *ud)
{
    const deep_t *d = ud;
    uint32_t held = DEEP_ROWS;

    for (uint32_t k = 1; k <= d->top; k++)
        held <<= d->two[k];
    h->cfg.budget.sparse_sets = 2;
    h->cfg.budget.references = held - d->full;
}

static uint32_t get_owner(const deep_t *d, uint32_t type)
{
    return (!type ? 0 : type <= d->split ? 1 : 2);
}

/*
** In 2 of 3 draws the second module goes, and the third one stays, so a type
** that no module declares is between pb:D0 and those of the third one. The list
** has the third module in the one, and does not have it in the other. In 1 of 6
** both go, and only the first module found their types. In 1 of 6, 2 modules
** of the list declare a type that none of them held, and there is no room for
** the references. In 1 of 6, the first module found the types of the third one,
** so in the order of the finds alone it would start after it.
*/
static void draw(deep_t *d, uint32_t turn, rules_rng_t *r)
{
    const bool shares = turn % 3 < 2;
    const bool listed = turn % 3 == 0;
    const bool ends = turn % 6 == 5;

    *d = (deep_t){ .top = 1 + shares + rules_below(r, DEEP_TYPES - 1 - shares),
        .late = rules_below(r, 2), .full = rules_below(r, 4),
        .again = rules_below(r, 2), .change = rules_below(r, 6) };
    d->change = d->change > DEEP_POINTS ? DEEP_POINTS : d->change;
    if (turn % 6 == 0) {
        d->change = DEEP_POINTS;
        d->again = d->full = true;
        d->late = false;
    }
    d->late |= ends || turn % 6 == 3;
    if ((shares || ends) && !d->change)
        d->change = DEEP_TURNED;
    d->split = shares + rules_below(r, d->top + 1 - 2 * shares);
    d->full &= d->change == DEEP_POINTS;
    d->listed[0] = true;
    for (uint32_t k = 1; k <= d->top; k++)
        d->two[k] = rules_below(r, 2);
    for (uint32_t i = 1; i < DEEP_MODULES; i++) {
        d->gone[i] = shares ? i == 1 : ends || rules_below(r, 2);
        d->listed[i] = !d->gone[i] && (shares ? listed : rules_below(r, 2));
    }
    if (d->split && d->split < d->top && d->gone[1] && !d->gone[2]
        && turn % 6 && !rules_below(r, 2))
        d->lacks = 1 + rules_below(r, d->split);
    for (uint32_t e = 0; e < DEEP_ROWS; e++) {
        d->value[e][0] = 1 + rules_below(r, 1000);
        d->value[e][1] = 1 + rules_below(r, 1000);
    }
}

/* If module i states a type: its own, or one below it that no module has. */
static bool states(const deep_t *d, uint32_t i, uint32_t type, bool now)
{
    const uint32_t owner = get_owner(d, type);
    const bool held = d->split && d->split < d->top && d->gone[1]
        && !d->gone[2] && type != d->lacks;

    return (owner == i || (now && owner == 1 && held && (i == 2
        || (!i && d->again))));
}

static void state(const deep_t *d, uint32_t i, bool now, plan_t *p,
    plan_module_t *m)
{
    uint32_t laid = now ? d->change : DEEP_MOVED;
    uint32_t count = 1;
    uint32_t size;

    *p = (plan_t){};
    *m = (plan_module_t){ .identity = ID[i], .file = FILES[i],
        .grants = NAMES, .grant_count = i == 1 ? 0 : DEEP_TYPES,
        .guarded = true, .reload = now, .spawns = DEEP_ROWS };
    for (uint32_t k = 0; k <= d->top; k++) {
        laid = k && k == d->lacks ? DEEP_MOVED : laid;
        count <<= d->two[k];
        size = LAID[laid].size * count;
        if (!states(d, i, k, now))
            continue;
        if (!k)
            plan_add(p, "t 1 %u %u %u %s { %s }", now && d->change
                == DEEP_MOVED ? BRIDGE_SPARSE_SET : BRIDGE_TABLE, size,
                LAID[laid].align, NAMES[k], LAID[laid].text);
        else
            plan_add(p, "t 1 1 %u %u %s { D%u v; %s}", size, LAID[laid].align,
                NAMES[k], k - 1, d->two[k] ? k == 1 ? "D0 w; " : k == 2
                ? "D1 w; " : k == 3 ? "D2 w; " : "D3 w; " : "");
    }
    if (!i && !now && d->late)
        plan_add(p, "g %u pb:D 0 0", d->top + 1);
    plan_add(p, "s update - - -");
}

/* Each entity has the last type, and each pb:D0 in it has the 2 values. */
static bool give(deep_t *d, plan_world_t *w)
{
    const char *const by = ID[get_owner(d, d->top)];
    uint32_t value[DEEP_WORDS];
    bool ok = !bridge_spawn(w->h.w, by, d->ids, DEEP_ROWS);

    for (uint32_t e = 0; ok && e < DEEP_ROWS; e++) {
        const bridge_edit_t x = { BRIDGE_EDIT_ATTACH, plan_find_type(w->h.w,
            NAMES[d->top]), d->ids[e], value };

        for (uint32_t i = 0; i < DEEP_WORDS; i++)
            value[i] = d->value[e][i % 2];
        ok = !bridge_write(w->h.w, by, &x, 1);
    }
    return (ok);
}

/*
** Each value of the last type, at the places that the descriptions of now give
** by the names of the fields, down to pb:D0. So the values are right, and the
** descriptions of the world agree with them.
*/
static bool judge(const deep_t *d, plan_world_t *w, rules_try_t *t)
{
    static const char *const FIELD[2] = { "a", "b" };
    const uint32_t type = plan_find_type(w->h.w, NAMES[d->top]);
    uint32_t got[DEEP_WORDS];
    kept_places_t p;
    uint32_t is;

    for (uint32_t i = 0; i < 2 * DEEP_ROWS; i++) {
        if (!kept_find_named(w->h.w, NAMES[d->top], FIELD[i % 2], &p)
            || bridge_read_value(w->h.w, d->ids[i / 2], type,
                (bridge_buffer_t){ got, sizeof(got) }) != 1)
            return (kept_fail(t, "no value or no description of '%s' after a "
                "change %u of pb:D0", NAMES[d->top], d->change));
        for (uint32_t k = 0; k < p.count; k++) {
            memcpy(&is, (uint8_t *)got + p.at[k], sizeof(is));
            if (is != d->value[i / 2][i % 2])
                return (kept_fail(t, "after a change %u of pb:D0, the place "
                    "%u of '%s' in '%s' has %u by the descriptions, and it "
                    "had %u", d->change, k, FIELD[i % 2], NAMES[d->top], is,
                    d->value[i / 2][i % 2]));
        }
    }
    return (true);
}

/* The one that refuses a change: the nearest type that is not in the list. */
static uint32_t find_holder(const deep_t *d)
{
    uint32_t k = 1;

    while (k <= d->top && (d->gone[get_owner(d, k)]
        || d->listed[get_owner(d, k)]))
        k++;
    return (d->change == DEEP_MOVED || k > d->top ? 0 : k);
}

/* The last type that takes the new layout: the highest one of the list. */
static uint32_t find_last(const deep_t *d)
{
    uint32_t last = 0;

    if (d->change == DEEP_MOVED)
        return (0);
    for (uint32_t k = 1; k <= d->top; k++)
        last = d->listed[get_owner(d, k)] ? k : last;
    return (last);
}

/* The module of pb:Near comes last, so its type is after all others. */
static bool load_near(const deep_t *d, plan_world_t *w)
{
    static plan_t p;
    const plan_module_t m = { .identity = NEAR, .file = "planned-four",
        .grants = NEAR_GRANTS, .grant_count = 2 };

    p = (plan_t){};
    plan_add(&p, "t 1 1 8 4 pb:Near { D0 v; }");
    return (!d->near || !plan_load(w, &p, &m));
}

static bool try_list(const deep_t *d, plan_world_t *w, bool full,
    rules_try_t *t)
{
    static plan_stated_t made[DEEP_MODULES];
    static plan_t p[DEEP_MODULES];
    bridge_artifact_t a[DEEP_MODULES];
    const uint32_t holder = find_holder(d);
    char want[PLAN_LINE] = "";
    plan_module_t m;
    uint32_t count = 0;
    int got;

    for (uint32_t i = DEEP_MODULES; i--;) {
        if (!d->listed[i])
            continue;
        state(d, i, true, &p[i], &m);
        plan_state(&made[i], w, &p[i], &m);
        a[count++] = made[i].a;
    }
    if (holder)
        (void)snprintf(want, sizeof(want), "and '%s', which module '%s' "
            "declares, has a field of it", d->near ? "pb:Near"
            : NAMES[holder], d->near ? NEAR : ID[get_owner(d, holder)]);
    else if (d->lacks && d->change != DEEP_MOVED)
        (void)snprintf(want, sizeof(want), "type '%s' has a field of '%s', "
            "which has another component layout here, and no module of the "
            "reload declares '%s' again", NAMES[d->lacks],
            NAMES[d->lacks - 1], NAMES[d->lacks]);
    else if (full)
        (void)snprintf(want, sizeof(want), "what it keeps another way, %u of "
            "its components, could not be moved", 1 + find_last(d));
    plan_forget();
    got = bridge_reload(w->h.w, a, count);
    return ((!got == !want[0] && (!got || plan_said(want))) || kept_fail(t,
        "a change %u of pb:D0 below %u types gives %d with %u modules, and "
        "not \"%s\": %s", d->change, d->top, got, count, want,
        plan_heard.error));
}

bool rules_kept_deep(uint32_t turn, rules_rng_t *r, rules_try_t *t)
{
    static uint32_t seen[6];
    static plan_t p;
    deep_t d;
    plan_world_t w = { .wide = true, .set = set_budget, .ud = &d };
    plan_module_t m;
    bool full;
    bool stays;
    bool ok;

    draw(&d, turn, r);
    d.near = find_holder(&d) > 1 && d.value[0][0] % 2;
    stays = !d.gone[get_owner(&d, d.top)];
    full = d.full && find_last(&d) == d.top && !find_holder(&d);
    ok = !plan_open(&w);
    for (uint32_t i = 0; ok && i < DEEP_MODULES; i++) {
        state(&d, i, false, &p, &m);
        ok = !plan_load(&w, &p, &m);
    }
    ok = ok && !bridge_run_phase(w.h.w, "update") && give(&d, &w);
    for (uint32_t i = 1; ok && i < DEEP_MODULES; i++)
        ok = !d.gone[i] || !bridge_unload(w.h.w, ID[i]);
    ok = ((ok && load_near(&d, &w)) || kept_fail(t, "no world: %s",
        plan_heard.error))
        && try_list(&d, &w, full, t) && (!stays || judge(&d, &w, t));
    ok = ok && (!bridge_run_phase(w.h.w, "update") || kept_fail(t, "no phase "
        "after a change of pb:D0: %s", plan_heard.error));
    seen[0] += find_holder(&d) > 1;
    seen[1] += !find_holder(&d) && find_last(&d) > 1 && d.split
        && d.gone[1];
    seen[4] += d.lacks && d.listed[2] && d.change;
    seen[2] += full && d.split && d.gone[1] && d.again;
    seen[5] += d.near;
    seen[3] += d.late && d.gone[1] && d.gone[2];
    rules_need("a type that holds another one deep", seen[0]);
    rules_need("a list that states a type again that no module had", seen[1]);
    rules_need("a list that lacks a type between 2 others", seen[4]);
    rules_need("a list with no room for a type that 2 modules declare", seen[2]);
    rules_need("a type that only its old finder has", seen[3]);
    rules_need("a near holder that comes after a deep one", seen[5]);
    plan_close(&w);
    return (ok);
}
