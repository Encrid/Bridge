/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_levels.h"

/* reach[a][b]: a runs before b. */
typedef struct {
    bool reach[LEVELS_NAMES][LEVELS_NAMES];
} levels_matrix_t;

/* A system that is loaded, in the order of the systems of the world. */
typedef struct {
    const levels_system_t *s;
    uint32_t m;
} levels_at_t;

static const char *const WHERE[LEVELS_PHASES] = { "in phase 'update'",
    "in phase 'present'", "at the barrier" };

static void close_matrix(levels_matrix_t *x)
{
    for (uint32_t k = 0; k < LEVELS_NAMES; k++)
        for (uint32_t i = 0; i < LEVELS_NAMES; i++)
            for (uint32_t j = 0; j < LEVELS_NAMES; j++)
                x->reach[i][j] = x->reach[i][j]
                    || (x->reach[i][k] && x->reach[k][j]);
}

static bool find_cycle(const levels_matrix_t *x, levels_refusal_t *no)
{
    no->cycle = false;
    for (uint32_t i = 0; i < LEVELS_NAMES; i++) {
        no->in[i] = x->reach[i][i];
        no->cycle = no->cycle || no->in[i];
    }
    return (no->cycle);
}

static void add_pairs(levels_matrix_t *x, const levels_pairs_t *p)
{
    for (uint32_t i = 0; i < p->count; i++)
        x->reach[p->pair[i][0]][p->pair[i][1]] = true;
    close_matrix(x);
}

static uint32_t list(const levels_state_t *s, levels_at_t *all)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < s->loaded; i++)
        for (uint32_t j = 0; j < s->m[s->order[i]].count; j++)
            all[n++] = (levels_at_t){ &s->m[s->order[i]].s[j], s->order[i] };
    return (n);
}

/* The order that the module of 2 systems states, by its chains alone. */
static void add_before(levels_matrix_t *x, const levels_state_t *s)
{
    for (uint32_t i = 0; i < s->loaded; i++) {
        const levels_module_t *m = &s->m[s->order[i]];

        for (uint32_t j = 0; j < m->count; j++)
            for (uint32_t k = 0; k < j; k++)
                if (m->s[j].before >> k & 1)
                    x->reach[m->s[k].name][m->s[j].name] = true;
    }
    close_matrix(x);
}

/* What 2 systems share: a type that both change, or that 1 writes. */
static bool conflict(const levels_system_t *a, const levels_system_t *b,
    char *what, size_t room)
{
    if (a->alone || b->alone) {
        snprintf(what, room, "run %s, one of them alone, and",
            WHERE[a->phase]);
        return (true);
    }
    for (uint32_t k = 0; k < LEVELS_TYPES; k++)
        if (a->changes & b->changes & 1u << k) {
            snprintf(what, room, "both attach or detach 'pa:T%u' %s, and", k,
                WHERE[a->phase]);
            return (true);
        }
    for (uint32_t i = 0; i < a->terms; i++)
        for (uint32_t j = 0; j < b->terms; j++)
            if (a->type[i] == b->type[j] && a->oper[i] != BRIDGE_NOT
                && b->oper[j] != BRIDGE_NOT && (a->access[i] == BRIDGE_WRITE
                    || b->access[j] == BRIDGE_WRITE)) {
                snprintf(what, room, "both touch 'pa:T%u' %s, one of them "
                    "writing it, and", a->type[i], WHERE[a->phase]);
                return (true);
            }
    return (false);
}

static bool find_unordered(const levels_at_t *all, uint32_t n,
    uint32_t phase, const levels_matrix_t by[2], levels_refusal_t *no)
{
    char what[128];

    for (uint32_t i = 0; i < n; i++)
        for (uint32_t j = i + 1; j < n; j++) {
            const levels_system_t *a = all[i].s;
            const levels_system_t *b = all[j].s;
            const levels_matrix_t *x = &by[all[i].m == all[j].m];

            if (a->phase != phase || b->phase != phase
                || x->reach[a->name][b->name] || x->reach[b->name][a->name]
                || !conflict(a, b, what, sizeof(what)))
                continue;
            snprintf(no->text, sizeof(no->text), "'%s' and '%s' %s %s",
                levels_name(a->name), levels_name(b->name), what,
                all[i].m == all[j].m ? "their module states no order of them"
                    : "no pair orders them");
            return (true);
        }
    return (false);
}

static uint32_t phase_of(const levels_at_t *all, uint32_t n, uint32_t name)
{
    for (uint32_t i = 0; i < n; i++)
        if (all[i].s->name == name)
            return (all[i].s->phase);
    return (UINT32_MAX);
}

/* The first pair of 2 systems that are loaded and run in 2 phases. */
static bool find_crossing(const levels_at_t *all, uint32_t n,
    const levels_pairs_t *p, levels_refusal_t *no)
{
    uint32_t a;
    uint32_t b;

    for (uint32_t i = 0; i < p->count; i++) {
        a = phase_of(all, n, p->pair[i][0]);
        b = phase_of(all, n, p->pair[i][1]);
        if (a == UINT32_MAX || b == UINT32_MAX || a == b)
            continue;
        snprintf(no->text, sizeof(no->text), "the [order] pair of '%s' and "
            "'%s' orders nothing: they run in different phases",
            levels_name(p->pair[i][0]), levels_name(p->pair[i][1]));
        return (true);
    }
    return (false);
}

/* The matrix of a phase: the closed pairs, and before, of its systems. */
static void make_phase(const levels_at_t *all, uint32_t n, uint32_t phase,
    const levels_matrix_t by[2], levels_matrix_t *x)
{
    *x = (levels_matrix_t){};
    for (uint32_t i = 0; i < n; i++)
        for (uint32_t j = 0; j < n; j++)
            if (all[i].s->phase == phase && all[j].s->phase == phase) {
                const uint32_t a = all[i].s->name;
                const uint32_t b = all[j].s->name;

                x->reach[a][b] = by[0].reach[a][b] || by[1].reach[a][b];
            }
    close_matrix(x);
}

/*
** A cycle names its first system in the order of the systems of the world:
** docs/intern/schedule/schedule_check.c.md.
*/
static bool find_first(const levels_at_t *all, uint32_t n,
    const levels_matrix_t *x, levels_refusal_t *no)
{
    uint32_t i = 0;

    if (!find_cycle(x, no))
        return (false);
    while (i < n && !no->in[all[i].s->name])
        i++;
    memset(no->in, 0, sizeof(no->in));
    no->in[all[i].s->name] = true;
    return (true);
}

/* Tells if the pairs alone are good. If not, no has each name of a cycle. */
bool levels_judge_pairs(const levels_pairs_t *p, levels_refusal_t *no)
{
    levels_matrix_t x = {};

    add_pairs(&x, p);
    snprintf(no->text, sizeof(no->text), "[order] contradicts itself: ");
    return (!find_cycle(&x, no));
}

bool levels_judge(const levels_state_t *s, levels_refusal_t *no)
{
    levels_at_t all[LEVELS_NAMES];
    const uint32_t n = list(s, all);
    levels_matrix_t by[2] = {};
    levels_matrix_t x;

    *no = (levels_refusal_t){};
    add_pairs(&by[0], &s->pairs);
    add_before(&by[1], s);
    if (find_crossing(all, n, &s->pairs, no))
        return (false);
    for (uint32_t phase = 0; phase < LEVELS_PHASES; phase++) {
        make_phase(all, n, phase, by, &x);
        snprintf(no->text, sizeof(no->text), "would run before itself %s: "
            "the [order] pairs and the orders that the modules state make a "
            "cycle", WHERE[phase]);
        if (find_first(all, n, &x, no)
            || find_unordered(all, n, phase, by, no))
            return (false);
    }
    return (true);
}

/*
** The names of the systems of a phase as they run on 1 thread: by the
** longest chain before each, then by the list of the systems. The tick moves 1
** time at each level, and at each of the 2 barriers around an exclusive system.
** The levels are those of all names.
*/
uint32_t levels_sort(const levels_state_t *s, uint32_t phase,
    uint32_t *names, uint32_t *ticks, uint32_t *level)
{
    levels_at_t all[LEVELS_NAMES];
    const uint32_t n = list(s, all);
    levels_matrix_t by[2] = {};
    levels_matrix_t x;
    uint32_t count = 0;

    add_pairs(&by[0], &s->pairs);
    add_before(&by[1], s);
    make_phase(all, n, phase, by, &x);
    memset(level, 0, LEVELS_NAMES * sizeof(*level));
    for (uint32_t round = 0; round < LEVELS_NAMES; round++)
        for (uint32_t a = 0; a < LEVELS_NAMES; a++)
            for (uint32_t b = 0; b < LEVELS_NAMES; b++)
                if (x.reach[a][b] && level[b] <= level[a])
                    level[b] = level[a] + 1;
    *ticks = 0;
    for (uint32_t at = 0; at < LEVELS_NAMES; at++) {
        const uint32_t before = count;

        for (uint32_t i = 0; i < n; i++)
            if (all[i].s->phase == phase && level[all[i].s->name] == at) {
                names[count++] = all[i].s->name;
                *ticks += 2 * all[i].s->alone;
            }
        *ticks += count > before;
    }
    return (count);
}
