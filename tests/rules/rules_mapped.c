/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** A deployment has 1 to 4 phases, and the config of a module maps 0 to 3
** names onto them, right or wrong. The systems of the module name phases of
** both lists. The model gives the phase of each system, or the first fault,
** by *bridge_phase_name_t* of docs/extern/bridge.h.md. A load, or a
** reload, with a fault gives its text and changes nothing: the systems of
** the last good instance run on, each in its phase alone.
*/
constexpr uint32_t MAPPED_NAMES = 6;
constexpr uint32_t MAPPED_PHASES = 4;
constexpr uint32_t MAPPED_MOST = 3;
constexpr uint32_t MAPPED_SYSTEMS = 4;
constexpr uint32_t MAPPED_TRIES = 12;
constexpr char MAPPED_ME[] = "pa:one@0.1.0";

static const char *const NAMES[MAPPED_NAMES] = { "update", "present", "tick",
    "updat", "a", "updated" };

typedef struct {
    plan_world_t w;
    rules_rng_t r;
    const char *phases[MAPPED_PHASES];
    uint32_t phase_count;
    bridge_phase_name_t map[MAPPED_MOST];
    uint32_t map_count;
    uint32_t in[MAPPED_SYSTEMS];
    uint32_t count;
    uint32_t next_in[MAPPED_SYSTEMS];
    uint32_t next_count;
    char says[PLAN_LINE];
} mapped_t;

static uint32_t find(const mapped_t *s, const char *name)
{
    uint32_t i = 0;

    while (i < s->phase_count && strcmp(s->phases[i], name))
        i++;
    return (i);
}

static void set_phases(host_t *h, void *ud)
{
    const mapped_t *s = ud;

    h->cfg.phases = s->phases;
    h->cfg.phase_count = s->phase_count;
}

static void set_map(bridge_module_config_t *cfg, void *ud)
{
    const mapped_t *s = ud;

    cfg->phases = s->map;
    cfg->phase_count = s->map_count;
}

/* Mostly a map of a new name onto a phase that is there. */
static void draw_map(mapped_t *s)
{
    static const char *const ODD[2] = { nullptr, "" };
    rules_rng_t *r = &s->r;

    s->map_count = rules_below(r, MAPPED_MOST + 1);
    for (uint32_t i = 0; i < s->map_count; i++) {
        s->map[i].from = NAMES[rules_below(r, MAPPED_NAMES)];
        s->map[i].to = rules_below(r, 8) ? s->phases[rules_below(r,
            s->phase_count)] : NAMES[rules_below(r, MAPPED_NAMES)];
        if (rules_below(r, 24) == 0)
            *(rules_below(r, 2) ? &s->map[i].from : &s->map[i].to)
                = ODD[rules_below(r, 2)];
    }
}

/* Gives the text of the first fault of entry i of the map, if it has one. */
static bool fault_map(mapped_t *s, uint32_t i)
{
    const bridge_phase_name_t *n = &s->map[i];

    if (!n->from || !*n->from || !n->to || !*n->to)
        return (snprintf(s->says, sizeof(s->says), "phase name %u of its "
            "config is unset", i) > 0);
    for (uint32_t k = 0; k < i; k++)
        if (!strcmp(s->map[k].from, n->from))
            return (snprintf(s->says, sizeof(s->says), "its config maps "
                "phase '%s' twice", n->from) > 0);
    for (uint32_t k = 0; k < i; k++)
        if (!strcmp(s->map[k].to, n->to))
            return (snprintf(s->says, sizeof(s->says), "its config maps "
                "phases '%s' and '%s' to one phase '%s'", s->map[k].from,
                n->from, n->to) > 0);
    if (find(s, n->to) < s->phase_count)
        return (false);
    return (snprintf(s->says, sizeof(s->says), "its config maps phase '%s' "
        "to '%s', which the deployment did not declare", n->from, n->to)
        > 0);
}

/* Gives the phase of a system, or the text of its fault. */
static uint32_t read_phase(mapped_t *s, const char *name)
{
    const uint32_t at = find(s, name);

    for (uint32_t i = 0; i < s->map_count; i++)
        if (!strcmp(s->map[i].from, name))
            return (find(s, s->map[i].to));
    if (at == s->phase_count)
        snprintf(s->says, sizeof(s->says), "a system names phase '%s', which "
            "the deployment did not declare", name);
    for (uint32_t i = 0; at < s->phase_count && i < s->map_count; i++)
        if (!strcmp(s->map[i].to, name)) {
            snprintf(s->says, sizeof(s->says), "a system names phase '%s' as "
                "it is, and its config also maps '%s' to that phase", name,
                s->map[i].from);
            break;
        }
    return (at);
}

/* The systems of the next instance: mostly a name that is there. */
static void draw_systems(mapped_t *s, plan_t *p)
{
    const char *name;
    const bridge_phase_name_t *n;

    s->next_count = 1 + rules_below(&s->r, MAPPED_SYSTEMS);
    for (uint32_t i = 0; i < s->next_count; i++) {
        name = s->phases[rules_below(&s->r, s->phase_count)];
        n = &s->map[rules_below(&s->r, s->map_count)];
        if (s->map_count && rules_below(&s->r, 2) && n->from && *n->from)
            name = n->from;
        if (rules_below(&s->r, 24) == 0)
            name = NAMES[rules_below(&s->r, MAPPED_NAMES)];
        plan_add(p, "s %s - - -", name);
        if (!s->says[0])
            s->next_in[i] = read_phase(s, name);
    }
}

/* Each phase runs its systems 1 time, and no other one. */
static bool judge_runs(mapped_t *s, uint32_t step, rules_try_t *t)
{
    for (uint32_t phase = 0; phase < s->phase_count; phase++) {
        uint32_t ran[MAPPED_SYSTEMS] = {};

        plan_forget();
        if (bridge_run_phase(s->w.h.w, s->phases[phase]))
            return (kept_fail(t, "step %u: phase %s fails: %s", step,
                s->phases[phase], plan_heard.error));
        for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
            if (!strcmp(plan_heard.r[i].text, "ran"))
                ran[(uint32_t)(plan_heard.r[i].system[1] - 'a')
                    % MAPPED_SYSTEMS]++;
        for (uint32_t i = 0; i < MAPPED_SYSTEMS; i++)
            if (ran[i] != (i < s->count && s->in[i] == phase))
                return (kept_fail(t, "step %u: system s%c runs %u times in "
                    "phase %s", step, (char)('a' + i), ran[i],
                    s->phases[phase]));
    }
    return (true);
}

static bool try_module(mapped_t *s, uint32_t step, rules_try_t *t)
{
    const plan_module_t m = { .identity = MAPPED_ME, .file = "planned",
        .guarded = true, .reload = s->count > 0, .state = set_map, .ud = s };
    plan_t p = {};
    int got;

    s->says[0] = '\0';
    draw_map(s);
    for (uint32_t i = 0; i < s->map_count && !s->says[0]; i++)
        (void)fault_map(s, i);
    draw_systems(s, &p);
    if (t->flag && !strcmp(t->flag, "deaf"))
        s->says[0] = '\0';
    plan_forget();
    got = plan_load(&s->w, &p, &m);
    if ((got != 0) != (s->says[0] != '\0'))
        return (kept_fail(t, "step %u gives %d, and the model says \"%s\": "
            "%s", step, got, s->says, plan_heard.error));
    if (got && !plan_said(s->says))
        return (kept_fail(t, "step %u says \"%s\", and not \"%s\"", step,
            plan_heard.error, s->says));
    if (!got) {
        s->count = s->next_count;
        memcpy(s->in, s->next_in, sizeof(s->in));
    }
    return (judge_runs(s, step, t));
}

static bool open_world(mapped_t *s, rules_try_t *t)
{
    const uint32_t from = rules_below(&s->r, MAPPED_NAMES);

    s->phase_count = 1 + rules_below(&s->r, MAPPED_PHASES);
    for (uint32_t i = 0; i < s->phase_count; i++)
        s->phases[i] = NAMES[(from + i) % MAPPED_NAMES];
    s->w = (plan_world_t){ .set = set_phases, .ud = s };
    return (!plan_open(&s->w) || kept_fail(t, "no world: %s",
        plan_heard.error));
}

bool rules_mapped(rules_try_t *t)
{
    static mapped_t s;
    uint32_t good = 0;
    bool ok;

    memset(&s, 0, sizeof(s));
    s.r.state = t->seed * 0x9e3779b97f4a7c15ull + 73;
    ok = open_world(&s, t);
    for (uint32_t i = 0; ok && i < MAPPED_TRIES; i++) {
        ok = try_module(&s, i, t);
        good += !s.says[0];
    }
    plan_close(&s.w);
    printf("mapped: seed %llu: %u loads, %u refusals\n",
        (unsigned long long)t->seed, good, MAPPED_TRIES - good);
    return (ok);
}
