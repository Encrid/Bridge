/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** A module states a random row of systems and observers, whose names, counts
** and lists of slots are at a limit or 1 past it. The model gives the first
** fault, by *add_system*, *observe* and the messages of
** docs/extern/bridge_abi.h.md. A row with no fault loads, and the world
** lists each statement in its order, if each 2 that change 1 type have an
** order. Else the load has the text of the
** fault, and the list stays as it was. A reload counts no system of the old
** instance.
*/
constexpr uint32_t STATED_MOST = 7;
constexpr uint32_t STATED_TYPES = 6;
constexpr uint32_t STATED_SLOTS = 8;
constexpr uint32_t STATED_NAMES = 13;
constexpr uint32_t STATED_GOOD = 8;
constexpr uint32_t STATED_TRIES = 12;
constexpr uint32_t STATED_OTHERS = 2;
constexpr char STATED_ME[] = "pa:one@0.1.0";

/* The first 8 are functions of tests/modules/planned.h. */
static const char *const NAMES[STATED_NAMES] = { "sa", "sb", "sc", "sd", "oa",
    "ob", "oc", "od", "init", "shutdown", "reload", "s@a", "s:a" };

static const char *const PHASES[2] = { "update", "present" };

typedef struct {
    uint32_t name;
    uint32_t phase;
    uint32_t terms;
    uint32_t change[STATED_SLOTS];
    uint32_t changes;
    uint32_t before[STATED_SLOTS];
    uint32_t befores;
    bool observer;
} stated_one_t;

typedef struct {
    plan_world_t w;
    rules_rng_t r;
    stated_one_t s[2][STATED_MOST];
    uint32_t count[2];
    uint32_t types;
    uint32_t systems;
    uint32_t terms;
    uint32_t turn;
    char says[PLAN_LINE];
} stated_t;

static void set_budget(host_t *h, void *ud)
{
    const stated_t *x = ud;

    h->cfg.budget.systems = x->systems;
    h->cfg.budget.terms = x->terms;
}

/* The count of the systems, or of the observers, of the row before at. */
static uint32_t count_kind(const stated_one_t *s, uint32_t at, bool observer)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < at; i++)
        n += s[i].observer == observer;
    return (n);
}

/* A list of slots below most, with 1 past it at times. */
static uint32_t draw_slots(rules_rng_t *r, uint32_t *slots, uint32_t most)
{
    uint32_t n = rules_below(r, (most < STATED_SLOTS ? most
        : STATED_SLOTS) + 1);

    for (uint32_t i = 0; i < STATED_SLOTS; i++)
        slots[i] = most ? rules_below(r, most) : 0;
    if (rules_below(r, 24) == 0 && n < STATED_SLOTS)
        n = most < STATED_SLOTS ? most + 1 : n;
    if (n && rules_below(r, 24) == 0)
        slots[rules_below(r, n)] = most + (rules_below(r, 2) ? 0
            : UINT32_MAX - most);
    return (n);
}

static void draw_one(stated_t *x, stated_one_t *row, uint32_t i)
{
    rules_rng_t *r = &x->r;
    stated_one_t *s = &row[i];

    *s = (stated_one_t){ .observer = rules_below(r, 3) == 0 };
    s->name = i < STATED_GOOD ? i : 0;
    if (rules_below(r, 24) == 0)
        s->name = rules_below(r, STATED_NAMES);
    if (!i && x->turn % 6 == 5)
        s->name = STATED_GOOD + x->turn / 6 % (STATED_NAMES - STATED_GOOD);
    s->phase = rules_below(r, 4) == 0;
    s->terms = rules_below(r, x->terms + 1 + (rules_below(r, 8) == 0));
    if (s->observer && !s->terms && rules_below(r, 8))
        s->terms = 1;
    if (!i && x->turn % 6 == 2) {
        s->observer = x->turn / 6 % 2;
        s->terms = x->terms + 1;
    }
    s->changes = draw_slots(r, s->change, x->types);
    s->befores = draw_slots(r, s->before, count_kind(row, i, s->observer));
}

/* The fault of the name, by the names of the row before it. */
static bool fault_name(stated_t *x, const stated_one_t *row, uint32_t i)
{
    const stated_one_t *s = &row[i];
    const char *what = s->observer ? "observer" : "system";
    const char *name = NAMES[s->name];
    const char *mark = strpbrk(name, "@:");

    if (mark)
        return (snprintf(x->says, sizeof(x->says), "'%s' has '%c' in it, and "
            "no %s may have '@' or ':' in its name", name, *mark, what) > 0);
    if (s->name >= STATED_GOOD)
        return (snprintf(x->says, sizeof(x->says), "'%s' is a reserved name, "
            "and no %s may take it", name, what) > 0);
    for (uint32_t k = 0; k < i; k++)
        if (row[k].name == s->name)
            return (snprintf(x->says, sizeof(x->says), "'%s' is registered "
                "twice", name) > 0);
    if (s->observer && !s->terms)
        return (snprintf(x->says, sizeof(x->says), "observer '%s' has no "
            "term, and so nothing to observe", name) > 0);
    return (false);
}

/* The faults of the slots, which come after each fault of a count. */
static bool fault_slots(stated_t *x, const stated_one_t *row, uint32_t i)
{
    const stated_one_t *s = &row[i];
    const char *what = s->observer ? "observer" : "system";
    const uint32_t own = count_kind(row, i, s->observer);

    for (uint32_t k = 0; k < s->changes; k++)
        if (s->change[k] >= x->types)
            return (snprintf(x->says, sizeof(x->says), "change %u of %s '%s' "
                "names slot %u, which it never declared", k, what,
                NAMES[s->name], s->change[k]) > 0);
    for (uint32_t k = 0; k < s->befores; k++) {
        uint32_t at = 0;

        if (s->before[k] >= own)
            return (snprintf(x->says, sizeof(x->says), "before %u of %s '%s' "
                "names slot %u, which is not an earlier %s", k, what,
                NAMES[s->name], s->before[k], what) > 0);
        while (row[at].observer != s->observer || count_kind(row, at,
            s->observer) != s->before[k])
            at++;
        if (!s->observer && row[at].phase != s->phase)
            return (snprintf(x->says, sizeof(x->says), "before %u of system "
                "'%s' names system '%s', which is of another phase", k,
                NAMES[s->name], NAMES[row[at].name]) > 0);
    }
    return (false);
}

static bool find_fault(stated_t *x, const stated_one_t *row, uint32_t i)
{
    const stated_one_t *s = &row[i];
    const char *what = s->observer ? "observer" : "system";
    const char *an = s->observer ? "n" : "";
    const uint32_t own = count_kind(row, i, s->observer);

    if (STATED_OTHERS + i >= x->systems)
        return (snprintf(x->says, sizeof(x->says), "it registers one more "
            "than [budget] systems of %u", x->systems) > 0);
    if (s->terms > x->terms)
        return (snprintf(x->says, sizeof(x->says), "a%s %s asks for %u "
            "terms, which is more than [budget] terms of %u", an, what,
            s->terms, x->terms) > 0);
    if (s->changes > x->types)
        return (snprintf(x->says, sizeof(x->says), "a%s %s states %u "
            "changes, and the module declared %u types", an, what,
            s->changes, x->types) > 0);
    if (fault_name(x, row, i))
        return (true);
    if (s->befores > own)
        return (snprintf(x->says, sizeof(x->says), "a%s %s states %u %ss "
            "before it, and the module registered %u", an, what, s->befores,
            what, own) > 0);
    return (fault_slots(x, row, i));
}

/* The systems before s: those that it states, and all before these. */
static uint32_t reach(const stated_one_t *row, uint32_t count, uint32_t i)
{
    uint32_t all = 0;

    for (uint32_t at = i; at-- > 0;)
        for (uint32_t k = 0; row[at].observer == row[i].observer
            && at < count && k < row[i].befores; k++)
            if (row[i].before[k] == count_kind(row, at, row[at].observer))
                all |= 1u << at | reach(row, count, at);
    return (all);
}

static bool is_changed(const stated_one_t *s, uint32_t type)
{
    uint32_t k = 0;

    while (k < s->changes && s->change[k] != type)
        k++;
    return (k < s->changes);
}

/* The first type that both change with no order of them, or STATED_SLOTS. */
static uint32_t find_shared(const stated_one_t *row, uint32_t count,
    uint32_t a, uint32_t b)
{
    if (row[a].observer != row[b].observer || (!row[a].observer
        && row[a].phase != row[b].phase) || (reach(row, count, b) >> a & 1))
        return (STATED_SLOTS);
    for (uint32_t k = 0; k < row[a].changes; k++)
        if (is_changed(&row[b], row[a].change[k]))
            return (row[a].change[k]);
    return (STATED_SLOTS);
}

/*
** The first 2 systems of a phase, then the first 2 observers, that change 1
** type and have no order: docs/extern/bridge_abi.h.md, *Conflicts*.
*/
static void find_conflict(stated_t *x, const stated_one_t *row,
    uint32_t count)
{
    static const char *const WHERE[3] = { "in phase 'update'",
        "in phase 'present'", "at the barrier" };

    for (uint32_t at = 0; at < 3 * count * count && !x->says[0]; at++) {
        const uint32_t a = at / count % count;
        const uint32_t b = at % count;
        const uint32_t kind = row[a].observer ? 2 : row[a].phase;
        uint32_t type;

        if (a >= b || kind != at / count / count)
            continue;
        type = find_shared(row, count, a, b);
        if (type < STATED_SLOTS)
            snprintf(x->says, sizeof(x->says), "'pa:one:%s' and 'pa:one:%s' "
                "both attach or detach 'pa:T%u' %s, and their module states "
                "no order of them", NAMES[row[a].name], NAMES[row[b].name],
                type, WHERE[kind]);
    }
}

static const char *put_list(char *text, const uint32_t *slots, uint32_t count)
{
    size_t at = 0;

    for (uint32_t i = 0; i < count; i++)
        at += (size_t)snprintf(text + at, 12, "%s%u", i ? "," : "",
            slots[i]);
    return (count ? text : "-");
}

static void add_line(plan_t *p, const stated_one_t *s)
{
    char text[2][STATED_SLOTS * 12 + 1];

    plan_add(p, "b %u %s %s %u %s %u %s %u", s->observer
        ? (uint32_t)BRIDGE_ON_ATTACH : 0, NAMES[s->name], PHASES[s->phase],
        s->terms, put_list(text[0], s->change, s->changes), s->changes,
        put_list(text[1], s->before, s->befores), s->befores);
}

/* The world lists the 2 systems of the other module, then the last row. */
static bool judge_list(const stated_t *x, uint32_t row, rules_try_t *t)
{
    bridge_system_row_t rows[STATED_MOST + STATED_OTHERS + 1];
    const int max = STATED_MOST + STATED_OTHERS + 1;
    const int n = bridge_list_systems(x->w.h.w, rows, max);

    if (n != (int)(STATED_OTHERS + x->count[row]))
        return (kept_fail(t, "the world lists %d systems, and not %u", n,
            STATED_OTHERS + x->count[row]));
    for (uint32_t i = 0; i < x->count[row]; i++) {
        const stated_one_t *s = &x->s[row][i];
        const bridge_system_row_t *is = &rows[STATED_OTHERS + i];

        if (strcmp(is->name, NAMES[s->name]) || is->terms != s->terms
            || (is->events != 0) != s->observer || strcmp(is->identity,
                STATED_ME) || (is->phase && strcmp(is->phase,
                    PHASES[s->phase])))
            return (kept_fail(t, "place %u is %s with %u terms, and not %s",
                i, is->name, is->terms, NAMES[s->name]));
    }
    return (true);
}

/* 1 load or reload of a new row. The last good row is s[good]. */
static bool try_row(stated_t *x, uint32_t *good, bool loaded, rules_try_t *t)
{
    const plan_module_t m = { .identity = STATED_ME, .file = "planned",
        .guarded = true, .reload = loaded };
    const uint32_t row = !*good;
    plan_t p = {};
    int got;

    x->says[0] = '\0';
    x->count[row] = 1 + rules_below(&x->r, STATED_MOST);
    for (uint32_t i = 0; i < x->types; i++)
        plan_add(&p, "t 1 1 4 4 pa:T%u { uint32_t v; }", i);
    for (uint32_t i = 0; i < x->count[row]; i++) {
        draw_one(x, x->s[row], i);
        add_line(&p, &x->s[row][i]);
        if (!x->says[0])
            (void)find_fault(x, x->s[row], i);
    }
    if (!x->says[0])
        find_conflict(x, x->s[row], x->count[row]);
    if (t->flag && !strcmp(t->flag, "deaf"))
        x->says[0] = '\0';
    plan_forget();
    got = plan_load(&x->w, &p, &m);
    if ((got != 0) != (x->says[0] != '\0') || (got && !plan_said(x->says)))
        return (kept_fail(t, "gives %d and says \"%s\", and the model says "
            "\"%s\"", got, plan_heard.error, x->says));
    if (!got)
        *good = row;
    return (judge_list(x, *good, t));
}

static bool open_world(stated_t *x, rules_try_t *t)
{
    const plan_module_t other = { .identity = "pb:two@0.1.0",
        .file = "planned-two" };
    plan_t p = {};

    x->types = STATED_TYPES - rules_below(&x->r, 3);
    x->terms = 2 + rules_below(&x->r, x->types - 1);
    x->systems = STATED_OTHERS + 4 + rules_below(&x->r, 4);
    x->w = (plan_world_t){ .set = set_budget, .ud = x };
    plan_add(&p, "s update - - -");
    plan_add(&p, "s present - - -");
    return ((!plan_open(&x->w) && !plan_load(&x->w, &p, &other))
        || kept_fail(t, "no world: %s", plan_heard.error));
}

bool rules_stated(rules_try_t *t)
{
    static stated_t x;
    uint32_t good = 0;
    uint32_t loads = 0;
    bool ok;

    memset(&x, 0, sizeof(x));
    x.r.state = t->seed * 0x9e3779b97f4a7c15ull + 83;
    x.turn = (uint32_t)t->seed * STATED_TRIES;
    ok = open_world(&x, t);
    for (uint32_t i = 0; ok && i < STATED_TRIES; i++) {
        ok = try_row(&x, &good, loads > 0, t);
        loads += !x.says[0];
        x.turn++;
    }
    plan_close(&x.w);
    printf("stated: seed %llu: %u loads, %u refusals\n",
        (unsigned long long)t->seed, loads, STATED_TRIES - loads);
    return (ok);
}
