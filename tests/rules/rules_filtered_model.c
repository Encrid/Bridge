/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_filtered.h"

static const char *const PHASES[2] = { "update", "present" };

/* The first term selects tables, and 1 of 3 terms writes. */
static void draw_terms(filtered_system_t *s, rules_rng_t *r)
{
    static const enum bridge_oper OPERS[5] = { BRIDGE_CHANGED, BRIDGE_AND,
        BRIDGE_CHANGED, BRIDGE_OPTIONAL, BRIDGE_NOT };
    const uint32_t first = rules_below(r, FILTERED_TYPES);
    filtered_term_t *k;

    s->count = 1 + rules_below(r, FILTERED_TERMS);
    for (uint32_t i = 0; i < s->count; i++) {
        k = &s->term[i];
        k->type = (first + i) % FILTERED_TYPES;
        k->oper = OPERS[rules_below(r, i ? 5 : 2)];
        k->access = k->oper != BRIDGE_NOT && rules_below(r, 3) == 0
            ? BRIDGE_WRITE : BRIDGE_READ;
    }
}

static void add_system(filtered_t *f, uint32_t i)
{
    const filtered_system_t *s = &f->s[i];
    char terms[64];
    char before[16] = "-";
    size_t at = 0;

    for (uint32_t k = 0; k < i; k++)
        if (f->s[k].phase == s->phase)
            snprintf(before, sizeof(before), "%u", k);
    for (uint32_t k = 0; k < s->count; k++)
        at += (size_t)snprintf(terms + at, sizeof(terms) - at, "%s%u.%u.%u",
            k ? "," : "", s->term[k].type, (uint32_t)s->term[k].access,
            (uint32_t)s->term[k].oper);
    if (s->adds)
        plan_add(&f->plan, "v %s %u %s %u %u", PHASES[s->phase],
            s->term[0].type, before, s->add, (uint32_t)s->copies);
    else
        plan_add(&f->plan, "s %s %s %s -", PHASES[s->phase], terms, before);
}

/* The systems of a phase run in the order of the plan. */
void filtered_draw(filtered_t *f, rules_rng_t *r)
{
    filtered_system_t *s;

    for (uint32_t k = 0; k < FILTERED_TYPES; k++)
        plan_add(&f->plan, "t 1 %u 4 4 pa:T%u { uint32_t v; }",
            (uint32_t)(k + 1 == FILTERED_TYPES ? BRIDGE_TOGGLE
                : BRIDGE_TABLE), k);
    f->count = 2 + rules_below(r, FILTERED_SYSTEMS - 1);
    for (uint32_t i = 0; i < f->count; i++) {
        s = &f->s[i];
        s->phase = rules_below(r, 2);
        draw_terms(s, r);
        s->adds = rules_below(r, 4) == 0;
        s->add = rules_below(r, FILTERED_TYPES);
        s->copies = s->adds && rules_below(r, 2);
        if (s->adds) {
            s->count = 1;
            s->term[0].access = BRIDGE_READ;
            s->term[0].oper = BRIDGE_CHANGED;
        }
        add_system(f, i);
    }
}

uint32_t filtered_count(const filtered_t *f, uint32_t mask)
{
    uint32_t n = 0;

    for (uint32_t e = 0; e < FILTERED_ROOM; e++)
        n += f->ids[e] && f->has[e] == mask;
    return (n);
}

/* A row that moves gives each column where it arrives the later mark. */
void filtered_move(filtered_t *f, uint32_t e, uint32_t to)
{
    const uint32_t from = f->has[e];

    f->has[e] = to;
    for (uint32_t k = 0; k < FILTERED_TYPES; k++)
        if ((from & to & 1u << k) && f->mark[from][k] > f->mark[to][k])
            f->mark[to][k] = f->mark[from][k];
    if (!filtered_count(f, from))
        memset(f->mark[from], 0, sizeof(f->mark[from]));
}

void filtered_give(filtered_t *f, uint32_t e, uint32_t k)
{
    filtered_move(f, e, f->has[e] | 1u << k);
    f->mark[f->has[e]][k] = f->now;
    f->on[e] = f->on[e] || k + 1 == FILTERED_TYPES;
}

/* Tells if the walk of a system has the table of a mask. */
static bool passes(const filtered_t *f, const filtered_system_t *s,
    uint32_t mask)
{
    bool changed = !s->ran || f->tick - s->tick > 1u << 30;
    bool filters = false;

    for (uint32_t i = 0; i < s->count; i++) {
        const filtered_term_t *k = &s->term[i];
        const bool has = mask >> k->type & 1;

        if ((k->oper == BRIDGE_NOT && has) || (!has && (k->oper == BRIDGE_AND
            || k->oper == BRIDGE_CHANGED)))
            return (false);
        filters = filters || k->oper == BRIDGE_CHANGED;
        changed = changed || (k->oper == BRIDGE_CHANGED
            && f->mark[mask][k->type] > s->seen);
    }
    return ((changed || !filters) && filtered_count(f, mask));
}

static const plan_record_t *next_said(filtered_t *f)
{
    const plan_record_t *k;

    while (f->heard < plan_heard.count && f->heard < PLAN_HEARD) {
        k = &plan_heard.r[f->heard++];
        if (!strcmp(k->text, "ran") || !strcmp(k->text, "gave")
            || !strcmp(k->text, "made"))
            return (k);
    }
    return (nullptr);
}

/* The rows and the tables that system i says. Gives the tables as bits. */
static bool judge_walk(filtered_t *f, uint32_t i, uint32_t *tables,
    rules_try_t *t)
{
    const plan_record_t *k = next_said(f);
    const size_t len = k ? strlen(k->system) : 0;
    uint32_t rows = 0;
    uint32_t n = 0;

    *tables = 0;
    for (uint32_t mask = 1; mask < FILTERED_MASKS; mask++) {
        if (!passes(f, &f->s[i], mask))
            continue;
        *tables |= 1u << mask;
        rows += filtered_count(f, mask);
        n++;
    }
    if (len && !strcmp(k->text, "ran") && k->system[len - 1] == (char)('a'
        + i) && k->arg[0] == rows && k->arg[1] == n)
        return (true);
    return (kept_fail(t, "step %u: system %u walks %u rows of %u tables, and "
        "'%s' of '%s' says %u of %u", (uint32_t)f->now, i, rows, n, k
        ? k->text : "nothing", k ? k->system : "", k ? k->arg[0] : 0, k
        ? k->arg[1] : 0));
}

/* A clone has the types of its source, and changes each of its columns. */
static bool follow_copy(filtered_t *f, uint32_t from, rules_try_t *t)
{
    const plan_record_t *k = next_said(f);
    uint32_t e = 0;

    while (e < FILTERED_ROOM && f->ids[e])
        e++;
    if (!k || strcmp(k->text, "made") || e == FILTERED_ROOM)
        return (kept_fail(t, "no clone of the entity %u at place %u: %s", from,
            e, k ? k->text : plan_heard.error));
    f->ids[e] = (uint64_t)k->arg[0] << 32 | k->arg[1];
    f->has[e] = f->has[from];
    f->on[e] = f->on[from];
    for (uint32_t i = 0; i < FILTERED_TYPES; i++)
        if (f->has[e] >> i & 1)
            f->mark[f->has[e]][i] = f->now;
    f->copied++;
    return (true);
}

/* An apply in the call of a system that runs alone is seen in this call. */
static bool judge_add(filtered_t *f, uint32_t i, uint32_t tables,
    rules_try_t *t)
{
    const plan_record_t *k = next_said(f);
    uint32_t e = 0;

    if (!k || strcmp(k->text, "gave"))
        return (kept_fail(t, "system %u gave nothing", i));
    while (e < FILTERED_ROOM && f->ids[e] != ((uint64_t)k->arg[0] << 32
        | k->arg[1]))
        e++;
    if (e == FILTERED_ROOM || !(tables >> f->has[e] & 1))
        return (kept_fail(t, "system %u gave a type to entity %u, which it "
            "does not walk", i, k->arg[1]));
    if (!f->s[i].copies)
        filtered_give(f, e, f->s[i].add);
    else if (!follow_copy(f, e, t))
        return (false);
    return (judge_walk(f, i, &tables, t));
}

/* The write terms of a system mark their columns in the tables it walks. */
static void mark_walk(filtered_t *f, filtered_system_t *s, uint32_t tables)
{
    for (uint32_t i = 0; i < s->count * FILTERED_MASKS; i++) {
        const filtered_term_t *k = &s->term[i / FILTERED_MASKS];
        const uint32_t mask = i % FILTERED_MASKS;

        if (k->access == BRIDGE_WRITE && (tables >> mask & 1)
            && (mask >> k->type & 1))
            f->mark[mask][k->type] = f->now;
    }
    s->ran = true;
    s->seen = f->now;
    s->tick = f->tick;
    f->now++;
}

/* Each system of the phase that is on walks its tables, and marks them. */
bool filtered_judge(filtered_t *f, uint32_t phase, rules_try_t *t)
{
    filtered_system_t *s;
    uint32_t tables;

    f->heard = 0;
    for (uint32_t i = 0; i < f->count; i++) {
        s = &f->s[i];
        if (s->phase != phase || s->off)
            continue;
        if (!judge_walk(f, i, &tables, t)
            || (s->adds && tables && !judge_add(f, i, tables, t)))
            return (false);
        mark_walk(f, s, tables);
    }
    return (!next_said(f) || kept_fail(t, "a system that is off, or of "
        "another phase, runs"));
}
