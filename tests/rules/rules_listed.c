/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_listed.h"

const char *const LISTED_NAMES[LISTED_MODULES] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0" };

const listed_stated_t LISTED_TYPE[LISTED_TYPES] = {
    { BRIDGE_STRUCT, BRIDGE_TABLE, 4, 4, "{ uint32_t v; }", false, true },
    { BRIDGE_STRUCT, BRIDGE_TABLE, 16, 8,
        "{ bridge_ref_clear_t a; bridge_ref_cascade_t b; }", true, false },
    { BRIDGE_STRUCT, BRIDGE_MESSAGE, 2, 2, "{ uint16_t v; }", false, false },
    { BRIDGE_TAG, BRIDGE_TOGGLE, 0, 1, "", true, true },
    { BRIDGE_ENUM, BRIDGE_TABLE, 4, 4, "uint32_t { A = 1 }", false, false }
};

/* 2 modules of 1 file share its statics, so each has a file of its own. */
static const char *const FILES[LISTED_MODULES] = { "planned", "planned-two",
    "planned-three" };

static const char *const PHASES[2] = { "update", "present" };

static uint32_t again;

/* Keeps where the name of a system is, or tells that it moved. */
static void keep_name(listed_t *l, const bridge_trace_t *t)
{
    const uint32_t module = (uint32_t)(t->name[1] - 'a');
    listed_name_t *n = l->names;

    if (module >= LISTED_MODULES)
        return;
    while (n < l->names + l->name_count && (n->len != t->name_len
        || memcmp(n->text, t->name, n->len) != 0))
        n++;
    if (n < l->names + l->name_count) {
        l->moved += n->at != t->name;
        again++;
        return;
    }
    *n = (listed_name_t){ .at = t->name, .len = t->name_len,
        .module = module };
    memcpy(n->text, t->name, t->name_len);
    l->name_count++;
}

static void hear_one(listed_t *l, uint32_t k, const bridge_trace_t *t)
{
    if (t->barrier)
        return;
    l->heard[k] += t->step == BRIDGE_TRACE_BEGIN;
    keep_name(l, t);
}

/* The 2 functions of the trace. */
static void hear_first(void *ud, const bridge_trace_t *t)
{
    hear_one(ud, 0, t);
}

static void hear_second(void *ud, const bridge_trace_t *t)
{
    hear_one(ud, 1, t);
}

/* The names of a module that goes, or that reloads, are good no more. */
static void drop_names(listed_t *l, uint32_t module)
{
    uint32_t kept = 0;

    if (l->still)
        return;
    for (uint32_t i = 0; i < l->name_count; i++)
        if (l->names[i].module != module)
            l->names[kept++] = l->names[i];
    l->name_count = kept;
}

static bool judge_names(const listed_t *l, rules_try_t *t)
{
    if (l->moved)
        return (kept_fail(t, "%u steps give a name at another place, and its "
            "module is the same", l->moved));
    for (uint32_t i = 0; !l->still && i < l->name_count; i++)
        if (memcmp(l->names[i].at, l->names[i].text, l->names[i].len) != 0)
            return (kept_fail(t, "the name %s that a trace gave has other "
                "bytes", l->names[i].text));
    return (true);
}

static bool is_loaded(const listed_t *l, uint32_t module)
{
    uint32_t i = 0;

    while (i < l->module_count && l->modules[i] != module)
        i++;
    return (i < l->module_count);
}

/* Takes the systems of a module out of the list, and keeps the others. */
static void drop_systems(listed_t *l, uint32_t module)
{
    uint32_t kept = 0;

    for (uint32_t i = 0; i < l->count; i++)
        if (l->s[i].module != module)
            l->s[kept++] = l->s[i];
    l->count = kept;
}

/*
** The operator of term i: docs/extern/bridge_abi.h.md, *bridge_term_t*. A group of
** BRIDGE_OR has 2 terms or more, a target term follows a term of references, and
** only a system with no target term has one of BRIDGE_CHANGED.
*/
static uint32_t draw_oper(listed_t *l, const listed_system_t *s, uint32_t i)
{
    static const uint32_t FIRST[4] = { BRIDGE_AND, BRIDGE_AND, BRIDGE_OR,
        BRIDGE_CHANGED };
    static const uint32_t NEXT[3] = { BRIDGE_AND, BRIDGE_NOT,
        BRIDGE_OPTIONAL };
    const listed_term_t *last = i ? &s->term[i - 1] : nullptr;
    const uint32_t kind = rules_below(&l->r, 4);

    if (!i)
        return (FIRST[s->observer ? kind % 3 : kind]
            == BRIDGE_OR && s->terms < 2 ? (uint32_t)BRIDGE_AND
            : FIRST[s->observer ? kind % 3 : kind]);
    if (last->oper == BRIDGE_OR && (i == 1 || kind))
        return (BRIDGE_OR);
    if (!s->observer && i == 1 && last->oper == BRIDGE_AND
        && last->type == LISTED_LINK && kind)
        return (kind % 2 ? BRIDGE_TARGET_AND : BRIDGE_TARGET_NOT);
    return (NEXT[kind % 3]);
}

/* An observer of a message hears it alone, with 1 term. */
static void draw_terms(listed_t *l, listed_system_t *s)
{
    static const uint32_t TYPES[3] = { LISTED_VALUE, LISTED_LINK,
        LISTED_MARK };

    s->events = !s->observer ? 0 : rules_below(&l->r, 4)
        ? 1 + rules_below(&l->r, 7) : (uint32_t)BRIDGE_ON_MESSAGE;
    s->terms = s->events == BRIDGE_ON_MESSAGE ? 1 : s->observer
        + rules_below(&l->r, LISTED_TERMS + 1 - s->observer);
    for (uint32_t i = 0; i < s->terms; i++) {
        listed_term_t *m = &s->term[i];

        m->oper = draw_oper(l, s, i);
        m->type = s->events == BRIDGE_ON_MESSAGE ? (uint32_t)LISTED_NEWS
            : TYPES[rules_below(&l->r, 3)];
        m->access = m->type == LISTED_VALUE && l->writes
            && rules_below(&l->r, 2)
            ? BRIDGE_WRITE : BRIDGE_READ;
        m->field = m->oper >= BRIDGE_TARGET_AND ? rules_below(&l->r, 2) : 0;
    }
    if (s->events == BRIDGE_ON_MESSAGE)
        s->term[0].oper = BRIDGE_AND;
}

/*
** A system or an observer of 1 module: its before names earlier ones, and each one
** if the module writes.
*/
static void draw_one(listed_t *l, plan_t *p, listed_system_t *s,
    const listed_system_t *own, uint32_t count)
{
    char terms[48] = "";
    char before[48] = "";

    s->phase = rules_below(&l->r, 2);
    draw_terms(l, s);
    for (uint32_t i = 0; i < s->terms; i++)
        snprintf(terms + strlen(terms), sizeof(terms) - strlen(terms),
            "%s%u.%u.%u", i ? "," : "", s->term[i].type, s->term[i].access,
            s->term[i].oper + 16 * s->term[i].field);
    for (uint32_t i = 0; i < count; i++)
        if (own[i].observer == s->observer && (rules_below(&l->r, 2)
            || l->writes) && (s->observer || own[i].phase == s->phase)) {
            s->before |= 1u << own[i].slot;
            snprintf(before + strlen(before), sizeof(before)
                - strlen(before), "%s%u", before[0] ? "," : "",
                own[i].slot);
        }
    if (s->observer)
        plan_add(p, "o %u %s %s - -", s->events, terms,
            before[0] ? before : "-");
    else
        plan_add(p, "s %s %s %s -", PHASES[s->phase], terms[0] ? terms
            : "-", before[0] ? before : "-");
}

/* Loads or reloads a module, whose new systems come at the end. */
static bool load(listed_t *l, uint32_t module, rules_try_t *t)
{
    const plan_module_t m = { .identity = LISTED_NAMES[module],
        .file = FILES[module], .reload = is_loaded(l, module) };
    const uint32_t count = rules_below(&l->r, LISTED_OWN + 1);
    listed_system_t own[LISTED_OWN] = {};
    uint32_t slots[2] = {};
    plan_t p = {};

    for (uint32_t i = 0; i < LISTED_TYPES; i++) {
        const listed_stated_t *c = &LISTED_TYPE[i];

        plan_add(&p, "t %u %u %u %u p%c:T%u %s", (uint32_t)c->kind + 8
            * c->keeps + 16 * c->skips, (uint32_t)c->storage, c->size,
            c->align, LISTED_NAMES[module][1], i, c->desc);
    }
    l->writes = rules_below(&l->r, 2);
    for (uint32_t i = 0; i < count; i++) {
        listed_system_t *s = &own[i];

        s->module = module;
        s->observer = rules_below(&l->r, 2);
        if (slots[s->observer] == LISTED_SYSTEMS)
            s->observer = !s->observer;
        s->slot = slots[s->observer]++;
        draw_one(l, &p, s, own, i);
        for (uint32_t k = 0; k < l->count; k++)
            s->off = s->off || (l->s[k].off && l->s[k].module == module
                && l->s[k].observer == s->observer && l->s[k].slot
                == s->slot);
    }
    if (plan_load(&l->w, &p, &m))
        return (kept_fail(t, "no load of %s: %s", LISTED_NAMES[module],
            plan_heard.error));
    if (!m.reload)
        l->modules[l->module_count++] = module;
    drop_systems(l, module);
    drop_names(l, module);
    memcpy(l->s + l->count, own, count * sizeof(*own));
    l->count += count;
    return (true);
}

static bool unload(listed_t *l, uint32_t module, rules_try_t *t)
{
    uint32_t kept = 0;

    if (bridge_unload(l->w.h.w, LISTED_NAMES[module]))
        return (kept_fail(t, "no unload: %s", plan_heard.error));
    for (uint32_t i = 0; i < l->module_count; i++)
        if (l->modules[i] != module)
            l->modules[kept++] = l->modules[i];
    l->module_count = kept;
    drop_systems(l, module);
    drop_names(l, module);
    return (true);
}

/* Turns a system off or on, or names a place past the list. */
static bool turn(listed_t *l, rules_try_t *t)
{
    const uint32_t at = rules_below(&l->r, 8) ? rules_below(&l->r,
        l->count) : l->count + rules_below(&l->r, 3);
    const bool on = rules_below(&l->r, 2) != 0;
    char says[80];
    int got;

    plan_forget();
    got = bridge_set_system(l->w.h.w, at, on);
    snprintf(says, sizeof(says), "no system is at place %u: the world lists "
        "%u", at, l->count);
    if (at < l->count)
        l->s[at].off = !on && !l->deaf;
    if ((got != 0) != (at >= l->count) || (got && !plan_said(says)))
        return (kept_fail(t, "bridge_set_system at %u of %u gives %d: %s",
            at, l->count, got, plan_heard.error));
    return (true);
}

/* A frame calls each system that is on, and tells the last function. */
static bool run(listed_t *l, rules_try_t *t)
{
    const uint32_t phase = rules_below(&l->r, 2);
    uint32_t want[2] = { l->heard[0], l->heard[1] };

    for (uint32_t i = 0; i < l->count; i++)
        if (!l->s[i].observer && !l->s[i].off && l->s[i].phase == phase) {
            l->s[i].calls++;
            if (l->hears)
                want[l->hears - 1]++;
        }
    if (bridge_run_phase(l->w.h.w, PHASES[phase]))
        return (kept_fail(t, "no frame: %s", plan_heard.error));
    return ((want[0] == l->heard[0] && want[1] == l->heard[1])
        || kept_fail(t, "the 2 functions of the trace hear %u and %u runs, "
            "and not %u and %u", l->heard[0], l->heard[1], want[0],
            want[1]));
}

static bool step(listed_t *l, rules_try_t *t)
{
    static const bridge_trace_fn_t HEARS[3] = { nullptr, hear_first,
        hear_second };
    const uint32_t module = rules_below(&l->r, LISTED_MODULES);
    const uint32_t kind = rules_below(&l->r, 8);

    if (kind < 3)
        return (load(l, module, t));
    if (kind == 3 && is_loaded(l, module))
        return (unload(l, module, t));
    if (kind == 4) {
        l->hears = rules_below(&l->r, 3);
        return (!bridge_set_trace(l->w.h.w, HEARS[l->hears], l->hears
            ? l : nullptr) || kept_fail(t, "no trace: %s",
            plan_heard.error));
    }
    return (kind < 6 ? turn(l, t) : run(l, t));
}

/* A module that must not be lost fails, and the world stops. */
static bool stop_world(listed_t *l, rules_try_t *t)
{
    const plan_module_t m = { .identity = "pe:five@0.1.0",
        .file = "planned-four", .failures = 1, .fails = true };
    plan_t p = {};

    plan_add(&p, "s update - - -");
    plan_add(&p, "r 0 0 1,1,1,1");
    if (plan_load(&l->w, &p, &m))
        return (kept_fail(t, "no last load: %s", plan_heard.error));
    (void)bridge_run_phase(l->w.h.w, "update");
    l->stopped = bridge_run_phase(l->w.h.w, "update") != 0;
    if (!l->stopped)
        return (kept_fail(t, "the world runs with a lost module"));
    for (uint32_t i = 0; i < l->count; i++) {
        const bool on = rules_below(&l->r, 2) != 0;

        if (bridge_set_system(l->w.h.w, i, on) || bridge_system_on(
            l->w.h.w, i) != on)
            return (kept_fail(t, "a stopped world does not take the switch "
                "of system %u: %s", i, plan_heard.error));
    }
    return (true);
}

bool rules_listed(rules_try_t *t)
{
    static listed_t l;
    bool ok;

    plan_room.leaves = true;
    memset(&l, 0, sizeof(l));
    l.r.state = t->seed * 0x9e3779b97f4a7c15ull + 79;
    l.deaf = t->flag && !strcmp(t->flag, "deaf");
    l.still = t->flag && !strcmp(t->flag, "still");
    l.w = (plan_world_t){ .profile = true, .wide = true };
    ok = !plan_open(&l.w) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < LISTED_STEPS; i++)
        ok = (i ? step(&l, t) : load(&l, rules_below(&l.r, LISTED_MODULES), t))
            && judge_names(&l, t) && listed_judge(&l, t)
            && listed_judge_types(&l, t);
    ok = ok && stop_world(&l, t);
    printf("listed: seed %llu: %u modules, %u systems\n",
        (unsigned long long)t->seed, l.module_count, l.count);
    plan_close(&l.w);
    rules_need("a name of the trace that comes again", again);
    return (ok);
}
