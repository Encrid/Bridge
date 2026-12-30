/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "../modules/played.h"
#include "rules_inputs.h"
#include "rules_olds.h"

/*
** The changes that the shutdown of an OLD instance queues. Each names a type
** that stays, moves, grows, shrinks or ends in the next version. They are
** changes as all others: docs/extern/bridge.h.md, *bridge_reload*. So these
** worlds of 1 draw end equal:
**
** - beside: the shutdown makes the changes, beside the new instance.
** - alone: the same, on a backend that is not side by side.
** - phased: the module makes them in its last phase, and its shutdown is silent.
**
** The reload gives the same result in each, with the same reason. If it is
** refused, only the phased world keeps its old instance. The world silent has no
** change. If its reload is refused, so is that of the world beside, before the
** shutdown. Then nothing changed, and a later shutdown makes the changes.
*/
constexpr uint32_t OLDS_TRIES = 4;
constexpr uint32_t OLDS_SENT = 512;

enum olds_ways : uint32_t { W_MOVES, W_ENDS, W_GOES, W_GROUP, W_STAYS,
    W_LATER, W_CARRIED, W_MESSAGE, W_LOSES, W_HEARD, W_SENT,
    W_WAITS, W_CHAIN, W_SMALL, W_ROOM, W_LEFT,
    W_GIVES, W_KEEPS, W_RANGE, W_NAMED, W_WENT, W_NEWS, W_NONE, OLDS_WAYS };

static const char *const WAYS[OLDS_WAYS] = {
    "a change of a shutdown of a type that moves",
    "a change of a type that ends",
    "a change of a type that goes with its entities",
    "a group with changes", "a refusal that keeps the old instance",
    "a shutdown with changes after a refusal",
    "a shutdown that gives a singleton a second carrier",
    "a shutdown that gives a message its first carrier",
    "a shutdown that gives a type with a loss its first row",
    "a change of a shutdown that another module hears",
    "a message of a shutdown that the world keeps",
    "a reload that is taken while changes wait",
    "a reload that is refused for a chain of observers",
    "a refusal for room while changes wait",
    "a shutdown that takes the last room",
    "a shutdown that ends a holder which had no room to go",
    "a refused instance whose words go back",
    "a refused instance whose words stay before those of a shutdown",
    "a shutdown whose words come from a second range",
    "a name of no entity that a failed reload keeps",
    "a holder that goes with an id that was never an entity",
    "a shutdown that names an entity which it just made",
    "a loss that the config accepts and that no row has" };

/* Each module can write each type that it finds. */
static const char *const GRANTS[OLDS_TYPES + 1] = { "pa:Go", "pa:T0",
    "pa:T1", "pa:T2", "pb:T3", "pb:T4", "pb:T5" };

/* No module of the reload, and it hears what their shutdowns give. */
static const char OUTSIDE[] = "pc:three@0.1.0";
static const char AFTER[] = "after the changes of its shutdown, ";

typedef struct {
    int got;
    bool stays;
    char why[PLAN_LINE];
    uint64_t id[OLDS_MOST];
    uint32_t count;
    uint32_t heard[3][OLDS_MOST + 1];
    bool phased;
    bool told;
    uint8_t sent[OLDS_TYPES][OLDS_SENT];
    uint32_t sent_len[OLDS_TYPES];
    olds_seen_t seen[2];
} olds_end_t;

static uint32_t find_id(const olds_end_t *e, uint32_t index)
{
    uint32_t n = 0;

    while (n < e->count && (uint32_t)e->id[n] != index)
        n++;
    return (n);
}

/*
** Takes the records of a call: the ids that each module made in a phase, after
** the first ones of its log, what the module outside heard, and the finds. The
** entities have their place in the list, as their ids differ from world to world.
*/
static bool take_made(const olds_t *x, olds_end_t *e, enum olds_phase phase,
    uint32_t i, uint32_t skips)
{
    uint32_t due = x->born[phase][i];

    for (uint32_t h = 0; h < plan_heard.count && h < PLAN_HEARD; h++) {
        const plan_record_t *r = &plan_heard.r[h];

        if (strcmp(r->text, "made") || strcmp(r->identity, plan_who[i]))
            continue;
        if (skips) {
            skips--;
        } else if (due) {
            e->id[e->count++] = (uint64_t)r->arg[0] << 32 | r->arg[1];
            due--;
        }
    }
    return (!due);
}

/*
** The end of a type can destroy entities after the shutdowns, and each module
** hears that. So what the modules of the reload hear is compared too. 2 triggers
** of an entity can come as 1, so the events of each entity are 1 set.
*/
static bool take_told(const olds_t *x, olds_end_t *e, rules_try_t *t)
{
    uint32_t who;

    for (uint32_t h = 0; h < plan_heard.count && h < PLAN_HEARD; h++) {
        const plan_record_t *r = &plan_heard.r[h];

        if (!strcmp(r->text, "found") && !r->arg[0])
            return (kept_fail(t, "%s finds another type than its own",
                r->identity));
        who = 0;
        while (who < x->modules && strcmp(r->identity, plan_who[who]))
            who++;
        if (strcmp(r->text, "told a") || (who < x->modules && e->phased))
            continue;
        e->heard[who == x->modules ? 2 : who][find_id(e, r->arg[1])]
            |= r->arg[0];
        e->told |= who == x->modules;
    }
    return (true);
}

/* The messages of a barrier, which the world has until the next one. */
static void take_sent(const olds_t *x, olds_end_t *e)
{
    for (uint32_t k = 0; k < x->types; k++) {
        const uint32_t type = plan_find_type(x->w.h.w, OLDS_NAMES[k]);
        uint8_t got[OLDS_SENT];
        int count = 0;

        if (type != UINT32_MAX && x->was[k].kind == OLDS_MESSAGE)
            count = bridge_read_messages(x->w.h.w, type, got, sizeof(got));
        for (int n = 0; n < count && e->sent_len[k] + 4 <= OLDS_SENT; n++) {
            memcpy(e->sent[k] + e->sent_len[k], got + 4 * n, 4);
            e->sent_len[k] += 4;
        }
    }
}

static bool load_outside(olds_t *x)
{
    plan_t p = {};

    plan_add(&p, "f %s 4", OLDS_GO);
    plan_add(&p, "o %u 0.1.1 - - -", OLDS_HEARS);
    return (!plan_load(&x->w, &p, &(plan_module_t){ .identity = OUTSIDE,
        .file = "planned-five", .grants = GRANTS, .grant_count = 1 }));
}

static bool edit(olds_t *x, uint32_t module, bridge_edit_t e)
{
    return (!bridge_write(x->w.h.w, plan_who[module], &e, 1));
}

/* The entities of the first init, and the values that both give. */
static void state_start(const olds_t *x, plan_t *p, const uint64_t *id,
    uint32_t i)
{
    if (i)
        olds_state_ids(id, p);
    else
        plan_add(p, "c 6 1 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0");
    for (uint32_t k = 0; k < x->types; k++) {
        char line[PLAN_LINE] = "";
        int len = 0;

        for (uint32_t e = 0; x->was[k].owner == i && e < OLDS_IDS; e++)
            if (x->start[e][k])
                len += snprintf(line + len, sizeof(line) - (size_t)len,
                    "%s%u,%u,%u,%u", len ? "," : "", PLAYED_ATTACH, e + 1,
                    x->place[i][k], x->start[e][k]);
        if (len)
            plan_add(p, "c 6 1 %s", line);
    }
}

static bool open(olds_t *x, olds_end_t *e)
{
    static const uint32_t zero[1];
    static plan_t p[2];
    bool ok;

    ok = !plan_open(&x->w);
    for (uint32_t i = 0; ok && i < x->modules; i++) {
        p[i] = (plan_t){};
        olds_state_types(x, &p[i], i, x->was);
        if (x->way != OLDS_SILENT)
            olds_state_calls(x, &p[i], OLDS_ENDS, i);
        state_start(x, &p[i], e->id, i);
        plan_forget();
        ok = !plan_load(&x->w, &p[i], &(plan_module_t){ .identity
            = plan_who[i], .file = i ? "planned-two" : "planned",
            .guarded = x->way != OLDS_ALONE, .grants = GRANTS,
            .grant_count = OLDS_TYPES + 1, .fails = x->fails });
        for (uint32_t h = 0; !i && h < plan_heard.count; h++)
            if (!strcmp(plan_heard.r[h].text, "made") && e->count < OLDS_IDS)
                e->id[e->count++] = (uint64_t)plan_heard.r[h].arg[0] << 32
                    | plan_heard.r[h].arg[1];
    }
    for (uint32_t n = 0; ok && n < OLDS_IDS; n++) {
        for (uint32_t k = 0; k < x->types; k++)
            ok = ok && (!x->off[n][k] || edit(x, x->was[k].owner,
                (bridge_edit_t){ BRIDGE_EDIT_TOGGLE, plan_find_type(x->w.h.w,
                OLDS_NAMES[k]), e->id[n], nullptr }));
        ok = ok && (!x->goes[n] || edit(x, 0, (bridge_edit_t){
            BRIDGE_EDIT_ATTACH, plan_find_type(x->w.h.w, OLDS_GO), e->id[n],
            zero }));
    }
    return (ok && load_outside(x));
}

/* The files of the new instances are not those of the old ones. */
static int reload(olds_t *x, const olds_end_t *e, const olds_type_t *to,
    bool later)
{
    static plan_t p[2];
    static char losses[2][2 * OLDS_TYPES][24];
    static const char *names[2][2 * OLDS_TYPES];
    plan_module_t m[2];

    for (uint32_t i = 0; i < x->modules; i++) {
        p[i] = (plan_t){};
        m[i] = plan_pair(i, !later || e->got);
        m[i].reload = true;
        m[i].guarded = x->way != OLDS_ALONE;
        m[i].fails = x->fails;
        m[i].grants = GRANTS;
        m[i].grant_count = OLDS_TYPES + 1;
        olds_state_types(x, &p[i], i, to);
        olds_state_ids(e->id, &p[i]);
        if (!later)
            olds_state_calls(x, &p[i], OLDS_NEXT, i);
        for (uint32_t k = 0; !later && k < x->types; k++)
            for (uint32_t n = 0; n < 2 && to[k].owner == i; n++) {
                snprintf(losses[i][m[i].loss_count], 24, n ? "%s.b" : "%s",
                    OLDS_NAMES[k]);
                names[i][m[i].loss_count] = losses[i][m[i].loss_count];
                m[i].loss_count += to[k].accepts[n];
            }
        m[i].losses = m[i].loss_count ? names[i] : nullptr;
    }
    plan_forget();
    return (plan_reload(&x->w, p, m, x->modules));
}

static bool take_ends(const olds_t *x, olds_end_t *e, rules_try_t *t)
{
    for (uint32_t i = 0; i < x->modules; i++)
        if (!take_made(x, e, OLDS_ENDS, i, 0))
            return (kept_fail(t, "a shutdown makes no entity: %s",
                plan_heard.error));
    take_sent(x, e);
    return (true);
}

/* The phases that make the calls of the shutdowns, 1 for each module. */
static bool play_phases(const olds_t *x, olds_end_t *e, rules_try_t *t)
{
    for (uint32_t i = 0; i < x->modules; i++) {
        plan_forget();
        if (bridge_run_phase(x->w.h.w, "update"))
            return (kept_fail(t, "no phase: %s", plan_heard.error));
        if (!take_made(x, e, OLDS_ENDS, i, 0))
            return (kept_fail(t, "a phase makes no entity: %s",
                plan_heard.error));
        take_sent(x, e);
        e->phased = true;
        if (!take_told(x, e, t))
            return (false);
        e->phased = false;
    }
    return (true);
}

/*
** A module that is not stopped runs, and hears nothing of before. If its
** on_error is fail, the world is stopped too.
*/
static bool judge_modules(const olds_t *x, bool stopped, rules_try_t *t)
{
    plan_forget();
    if (bridge_run_phase(x->w.h.w, "update") != (stopped && x->fails))
        return (kept_fail(t, "the world does not go on, or goes on: %s",
            plan_heard.error));
    for (uint32_t i = 0; i < x->modules; i++)
        if (plan_is_stopped(x->w.h.w, plan_who[i]) != stopped
            || (plan_count_said("ran", plan_who[i]) != 0) == stopped)
            return (kept_fail(t, "%s is%s stopped, and runs %u times",
                plan_who[i], stopped ? " not" : "", plan_count_said("ran",
                plan_who[i])));
    return (plan_count_said("told a", "") == 0
        || kept_fail(t, "a module hears a change of before"));
}

/* The reason of a refusal, from the first record that gives one. */
static void take_why(olds_end_t *e)
{
    const char *at = nullptr;

    for (uint32_t h = 0; !at && h < plan_heard.count && h < PLAN_HEARD; h++)
        at = strstr(plan_heard.r[h].text, "reloaded: ");
    snprintf(e->why, sizeof(e->why), "%s", at ? at + 10 : plan_heard.error);
}

/*
** Runs a world to its end. A refusal that keeps the old instance leaves the
** world as it was, to the byte. Then the same shutdown comes at the later reload,
** whose types are those of before.
*/
static bool run(olds_t *x, olds_end_t *e, rules_try_t *t)
{
    const bool ends = x->way == OLDS_BESIDE || x->way == OLDS_ALONE;
    const olds_type_t *types;
    uint64_t sums[2] = {};
    bool stopped;

    if (x->way == OLDS_PHASED && !play_phases(x, e, t))
        return (false);
    (void)bridge_checksum(x->w.h.w, &sums[0]);
    e->got = reload(x, e, x->to, false);
    (void)bridge_checksum(x->w.h.w, &sums[1]);
    stopped = plan_is_stopped(x->w.h.w, plan_who[0]);
    e->stays = e->got && !stopped;
    if (e->got)
        take_why(e);
    if (e->stays && sums[0] != sums[1])
        return (kept_fail(t, "a refused reload changes the world: %s", e->why));
    if (stopped && !ends)
        return (kept_fail(t, "a silent shutdown stops a module: %s", e->why));
    if (ends && !e->stays && !take_ends(x, e, t))
        return (false);
    for (uint32_t i = 0; !e->got && i < x->modules; i++)
        if (!take_made(x, e, OLDS_NEXT, i, ends ? x->born[OLDS_ENDS][i] : 0))
            return (kept_fail(t, "a new instance makes no entity: %s",
                plan_heard.error));
    if (!take_told(x, e, t))
        return (false);
    types = e->got ? x->was : x->to;
    if (!e->stays)
        olds_look(x, types, e->id, e->count, &e->seen[0]);
    if (!judge_modules(x, stopped, t))
        return (false);
    if (reload(x, e, types, true))
        return (kept_fail(t, "a later reload is refused: %s",
            plan_heard.error));
    if (ends && e->stays && !take_ends(x, e, t))
        return (false);
    if (e->stays && !take_told(x, e, t))
        return (false);
    olds_look(x, types, e->id, e->count, &e->seen[1]);
    return (judge_modules(x, false, t));
}

/* Whether 2 worlds are equal, of which the first one is the phased one. */
static bool judge_ends(const olds_t *x, const olds_end_t *a,
    const olds_end_t *b, rules_try_t *t)
{
    const bool blames = x->way == OLDS_BESIDE && a->got && !b->stays;
    const char *why = b->why;

    if (blames && strncmp(why, AFTER, sizeof(AFTER) - 1))
        return (kept_fail(t, "the reason does not blame the shutdown: %s",
            why));
    why += blames ? sizeof(AFTER) - 1 : 0;
    if (!a->got != !b->got || (!b->stays && strcmp(a->why, why)))
        return (kept_fail(t, "a reload with changes of a shutdown gives %d, "
            "and with those of a phase %d: %.80s: %.80s", b->got, a->got, why,
            a->why));
    for (uint32_t i = 0; i < 3; i++)
        for (uint32_t n = 0; n <= OLDS_MOST; n++)
            if (a->heard[i][n] != b->heard[i][n])
                return (kept_fail(t, "%s hears the events %u of entity %u, and "
                    "%u after a phase", i < 2 ? plan_who[i] : OUTSIDE,
                    b->heard[i][n], n, a->heard[i][n]));
    if (!b->stays && !a->stays && !olds_compare(&a->seen[0], &b->seen[0], t))
        return (false);
    return (olds_compare(&a->seen[1], &b->seen[1], t));
}

/*
** A type that the reload does not change keeps the messages of the shutdown. The
** others lose them.
*/
static bool judge_sent(const olds_t *x, const olds_end_t *a,
    const olds_end_t *b, uint32_t *ways, rules_try_t *t)
{
    for (uint32_t k = 0; k < x->types; k++) {
        const olds_type_t *to = &x->to[k];
        const bool held = b->got || (!olds_is_changed(&x->was[k], to)
            && (to->owner != OLDS_NONE || to->knows[0] || to->knows[1]));
        const uint32_t len = held ? a->sent_len[k] : 0;

        ways[W_SENT] += len != 0;
        if (b->sent_len[k] != len || memcmp(a->sent[k], b->sent[k], len))
            return (kept_fail(t, "%s has %u bytes of messages, and not %u",
                OLDS_NAMES[k], b->sent_len[k], len));
    }
    return (true);
}

static void count_ways(const olds_t *x, const olds_end_t *e, uint32_t *ways)
{
    const char *const TEXTS[3] = { "not moved to a singleton",
        "not moved to a message", "would lose" };

    for (uint32_t n = 0; n < 3; n++)
        ways[W_CARRIED + n] += e->got && !e->stays && strstr(e->why, TEXTS[n]);
    ways[W_STAYS] += e->stays;
    ways[W_LATER] += e->stays && x->call_count[OLDS_ENDS][0] > OLDS_EACH;
    ways[W_HEARD] += e->told;
    for (uint32_t i = 0; !e->got && i < x->modules; i++)
        for (uint32_t c = 0; c < x->call_count[OLDS_ENDS][i]; c++) {
            const olds_call_t *call = &x->calls[OLDS_ENDS][i][c];
            const uint32_t k = call->type;

            if (k == OLDS_NONE || call->op == PLAYED_CLONE
                || call->op == PLAYED_FIND)
                continue;
            ways[W_GROUP] += x->modules > 1;
            ways[W_ENDS] += x->to[k].owner == OLDS_NONE;
            ways[W_GOES] += x->to[k].owner == OLDS_NONE && x->was[k].deletes;
            ways[W_MOVES] += x->to[k].owner != OLDS_NONE
                && olds_is_changed(&x->was[k], &x->to[k]);
        }
}

/*
** A config can accept a loss which no row makes: of b in a type with no carrier, or
** of the rows that are off, of which there are none. That reload is refused. If only
** a type with no carrier changes, there is no other cause, and the record says it.
*/
static bool judge_loss(const olds_t *x, const olds_end_t *e, uint32_t *ways,
    rules_try_t *t)
{
    static const char NOTHING[] = "and loses nothing of that name";
    uint32_t others = 0;
    bool none = false;

    for (uint32_t k = 0; k < x->types; k++) {
        const olds_type_t *to = &x->to[k];
        bool has = false;
        bool off = false;

        for (uint32_t i = 0; i < OLDS_IDS; i++) {
            has = has || x->start[i][k];
            off = off || x->off[i][k];
        }
        others += has && olds_is_changed(&x->was[k], to);
        none = none || (to->owner != OLDS_NONE && ((to->accepts[0] && !off)
            || (to->accepts[1] && !has)));
    }
    ways[W_NONE] += none && !others;
    return (!none || (e->got && (others || strstr(e->why, NOTHING)))
        || kept_fail(t, "a config accepts a loss that no row has, and the "
        "reload gives %d: %s", e->got, e->why));
}

/*
** The 4 worlds of a draw. A config that accepts a loss which no row makes is
** refused before the shutdown alone, so then the phased world is another one.
*/
static bool try_draw(const olds_t *drawn, uint32_t *ways, rules_try_t *t)
{
    static const enum olds_world ORDER[OLDS_WORLDS] = { OLDS_SILENT,
        OLDS_PHASED, OLDS_BESIDE, OLDS_ALONE };
    static olds_end_t e[OLDS_WORLDS];
    static olds_t x;
    bool ok = true;
    bool same;

    for (uint32_t i = 0; ok && i < OLDS_WORLDS - (drawn->modules > 1); i++) {
        x = *drawn;
        x.way = ORDER[i];
        e[x.way] = (olds_end_t){};
        if (!open(&x, &e[x.way])) {
            plan_close(&x.w);
            olds_tell(&x, t);
            return (kept_fail(t, "no world: %s", plan_heard.error));
        }
        ok = run(&x, &e[x.way], t) && (x.way != OLDS_SILENT
            || judge_loss(&x, &e[x.way], ways, t));
        plan_close(&x.w);
        same = !strstr(e[OLDS_PHASED].why, "and loses nothing")
            && (x.way != OLDS_BESIDE || !e[OLDS_SILENT].got
            || e[OLDS_PHASED].got);
        if (ok && x.way == OLDS_BESIDE && e[OLDS_SILENT].got)
            ok = (e[x.way].stays && !strcmp(e[x.way].why, e[OLDS_SILENT].why))
                || kept_fail(t, "a cause of before is not found before the "
                    "shutdown: %s", e[x.way].why);
        if (ok && i > 1 && (same || x.way == OLDS_ALONE))
            ok = judge_ends(&x, &e[OLDS_PHASED], &e[x.way], t)
                && judge_sent(&x, &e[OLDS_PHASED], &e[x.way], ways, t);
        if (x.way == OLDS_BESIDE)
            count_ways(&x, &e[x.way], ways);
        if (!ok)
            olds_tell(&x, t);
    }
    return (ok);
}

/*
** The modules keep the ids that they made in their own memory, which no image
** holds. So these worlds meet no new one. rules_relisted.c and the parts of the
** area reload do that.
*/
bool rules_olds(rules_try_t *t)
{
    static uint32_t ways[OLDS_WAYS];
    static olds_t drawn;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 1009 };
    bool ok = true;

    inputs_meet(false);
    for (uint32_t i = 0; ok && i < OLDS_TRIES; i++) {
        olds_draw(&drawn, &r);
        ok = try_draw(&drawn, ways, t) && olds_try_waits(&r, &ways[W_WAITS], t)
            && olds_try_share(&r, &ways[W_GIVES], t);
    }
    for (uint32_t i = 0; i < OLDS_WAYS; i++)
        rules_need(WAYS[i], ways[i]);
    return (ok);
}
