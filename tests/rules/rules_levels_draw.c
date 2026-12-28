/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_levels.h"

const char *const LEVELS_ID[LEVELS_MODULES] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0" };

/*
** The full name of a system: the first 4 names of a module are systems, and
** the others are observers. The last name of all is never loaded.
*/
const char *levels_name(uint32_t name)
{
    static const char *const MODULES[LEVELS_MODULES] = { "pa:one", "pb:two",
        "pc:three" };
    static char out[LEVELS_NAMES][24];
    const uint32_t i = name % LEVELS_OWN;

    if (name == LEVELS_NAMES - 1)
        return ("pd:none:sa");
    snprintf(out[name], sizeof(out[name]), "%s:%c%c",
        MODULES[name / LEVELS_OWN], i < 4 ? 's' : 'o',
        (char)('a' + (i < 4 ? i : i - 4)));
    return (out[name]);
}

static void draw_terms(levels_system_t *s, rules_rng_t *r)
{
    static const enum bridge_oper OPERS[4] = { BRIDGE_AND, BRIDGE_AND,
        BRIDGE_OPTIONAL, BRIDGE_NOT };
    const bool hears = s->phase == LEVELS_PHASES - 1;

    s->terms = 1 + rules_below(r, LEVELS_TERMS);
    for (uint32_t i = 0; i < s->terms; i++) {
        s->type[i] = rules_below(r, LEVELS_TYPES);
        while (i && s->type[i] == s->type[0])
            s->type[i] = rules_below(r, LEVELS_TYPES);
        s->access[i] = 1 + (rules_below(r, 6) == 0);
        s->oper[i] = i ? OPERS[rules_below(r, hears ? 3 : 4)] : BRIDGE_AND;
    }
    if (!s->alone && rules_below(r, 6) == 0)
        s->changes = 1u << rules_below(r, LEVELS_TYPES);
}

/*
** A module states each system before most of the later ones of its phase.
** One that runs alone is no system of before, since the plan has none. 1 of 4
** modules has 1 system, in the other phase at times. In 1 of 3, each system
** writes the same type, so it conflicts with many.
*/
void levels_draw_module(levels_module_t *m, uint32_t which, rules_rng_t *r)
{
    const bool one = rules_below(r, 4) == 0;
    const bool busy = rules_below(r, 3) == 0;
    const uint32_t systems = one ? 1 : 1 + rules_below(r, 4);
    const uint32_t count = systems + (one ? 0 : rules_below(r,
        LEVELS_OWN - 3));

    *m = (levels_module_t){ .count = count };
    for (uint32_t i = 0; i < count; i++) {
        levels_system_t *s = &m->s[i];

        s->name = which * LEVELS_OWN + (i < systems ? i : 4 + i - systems);
        s->phase = i < systems ? (s->name + (rules_below(r, one ? 2 : 8)
            == 0)) % 2
            : LEVELS_PHASES - 1;
        s->alone = i < systems && rules_below(r, 16) == 0;
        draw_terms(s, r);
        if (busy) {
            s->type[0] = 0;
            s->access[0] = BRIDGE_WRITE;
            s->terms = 1;
        }
        if (s->alone) {
            s->terms = 1;
            s->access[0] = BRIDGE_READ;
        }
        for (uint32_t j = 0; j < i && !s->alone; j++)
            if (m->s[j].phase == s->phase && rules_below(r, 8))
                s->before |= 1u << j;
    }
}

/*
** 2 pairs that no order of 1 module contradicts, but the orders of 2 modules
** do: the later system of each runs before the first of the other.
*/
static void draw_ring(levels_pairs_t *p, rules_rng_t *r)
{
    static const uint32_t ENDS[LEVELS_PHASES][2] = { { 0, 2 }, { 1, 3 },
        { 4, 5 } };
    const uint32_t *end = ENDS[rules_below(r, LEVELS_PHASES)];
    const uint32_t a = rules_below(r, LEVELS_MODULES);
    const uint32_t b = (a + 1 + rules_below(r, LEVELS_MODULES - 1))
        % LEVELS_MODULES;

    p->count = 2;
    p->pair[0][0] = a * LEVELS_OWN + end[1];
    p->pair[0][1] = b * LEVELS_OWN + end[0];
    p->pair[1][0] = b * LEVELS_OWN + end[1];
    p->pair[1][1] = a * LEVELS_OWN + end[0];
}

/*
** Pairs of a random order of the names, so they make no cycle: each name
** and the next one of its phase, or some of them. 1 of 6 sets has a pair
** the other way, and 1 of 12 a pair of 2 phases. 1 of 8 sets is a ring.
** 1 of 8 is empty, or 3 if all modules run, so many systems have no order.
*/
void levels_draw_pairs(levels_pairs_t *p, const levels_state_t *s,
    rules_rng_t *r)
{
    const bool all = rules_below(r, 2) != 0;
    const bool turns = rules_below(r, 6) == 0;
    const bool crosses = rules_below(r, 12) == 0;
    uint32_t last[LEVELS_PHASES] = { UINT32_MAX, UINT32_MAX, UINT32_MAX };
    uint32_t rank[LEVELS_NAMES] = {};
    uint32_t phase;
    uint32_t k;

    k = rules_below(r, 8);
    p->count = 0;
    if (!k)
        draw_ring(p, r);
    if (k < (s->loaded == LEVELS_MODULES ? 4 : 2))
        return;
    for (uint32_t i = 0; i < LEVELS_NAMES; i++) {
        k = rules_below(r, i + 1);
        rank[i] = rank[k];
        rank[k] = i;
    }
    for (uint32_t i = 0; i < LEVELS_NAMES; i++) {
        phase = rank[i] % LEVELS_OWN < 4 ? rank[i] % 2 : LEVELS_PHASES - 1;
        for (uint32_t m = 0; m < LEVELS_MODULES; m++)
            for (uint32_t j = 0; j < s->m[m].count; j++)
                if (s->m[m].s[j].name == rank[i] && !(crosses && !(i % 5)))
                    phase = s->m[m].s[j].phase;
        if (last[phase] != UINT32_MAX && (all || rules_below(r, 2))) {
            const bool turned = turns && rules_below(r, 8) == 0;

            p->pair[p->count][turned] = last[phase];
            p->pair[p->count++][!turned] = rank[i];
        }
        last[phase] = rank[i];
    }
}

bool levels_drop_pair(levels_pairs_t *p, const levels_state_t *s,
    uint32_t from)
{
    levels_state_t less = *s;
    levels_refusal_t no;

    for (uint32_t n = 0; n < s->pairs.count; n++) {
        const uint32_t k = (from + n) % s->pairs.count;

        less.pairs = s->pairs;
        less.pairs.count--;
        memmove(less.pairs.pair[k], less.pairs.pair[k + 1],
            (less.pairs.count - k) * sizeof(less.pairs.pair[0]));
        if (!levels_judge(&less, &no)) {
            *p = less.pairs;
            return (true);
        }
    }
    return (false);
}

static int put_list(char *out, size_t room, uint32_t mask, uint32_t from)
{
    int at = 0;

    for (uint32_t i = from; i < 32; i++)
        if (mask >> i & 1)
            at += snprintf(out + at, room - (size_t)at, "%s%u",
                at ? "," : "", i - from);
    return (at ? at : snprintf(out, room, "-"));
}

/* The lines of a module: its types, then its systems in their order. */
void levels_plan(const levels_module_t *m, plan_t *p)
{
    static const char *const PHASES[2] = { "update", "present" };
    char terms[48];
    char before[24];
    char changes[24];
    uint32_t systems = 0;
    int at;

    p->count = 0;
    for (uint32_t k = 0; k < LEVELS_TYPES; k++)
        plan_add(p, "t 1 1 4 4 pa:T%u { uint32_t v; }", k);
    for (uint32_t i = 0; i < m->count; i++) {
        const levels_system_t *s = &m->s[i];

        at = 0;
        for (uint32_t k = 0; k < s->terms; k++)
            at += snprintf(terms + at, sizeof(terms) - (size_t)at,
                "%s%u.%u.%u", k ? "," : "", s->type[k], s->access[k],
                (uint32_t)s->oper[k]);
        systems += s->phase < LEVELS_PHASES - 1;
        (void)put_list(before, sizeof(before), s->before, s->phase
            < LEVELS_PHASES - 1 ? 0 : systems);
        (void)put_list(changes, sizeof(changes), s->changes, 0);
        if (s->phase == LEVELS_PHASES - 1)
            plan_add(p, "o %u %s %s %s -", (uint32_t)BRIDGE_ON_ATTACH, terms,
                before, changes);
        else if (s->alone)
            plan_add(p, "x %s %u 0 0", PHASES[s->phase], s->type[0]);
        else
            plan_add(p, "s %s %s %s %s", PHASES[s->phase], terms, before,
                changes);
    }
}
