/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_load.h"

/*
** The rule of a load: a refused load leaves the world as it was, the same
** usage, types and modules. A load refused at its check stops nothing, as no
** module exists yet. A load that fails later, also by a setting that no field
** takes, stops the world when its on_error is fail, and is skipped when it is
** skip. A load whose spawns do
** not fit in the free ids is refused. A stopped world refuses each load but
** one of the stem that stopped it, and that load, once it loads, lets the
** world run again.
*/

constexpr uint64_t RAL_ENTITIES = 256;
constexpr uint32_t RAL_STEPS = 8;

enum { RAL_GOOD, RAL_BAD_INIT, RAL_NO_BACKEND, RAL_TOO_MANY, RAL_REPAIR,
    RAL_BAD_KEY, RAL_KINDS };

static const char *const KINDS[RAL_KINDS] = { "good loads", "failed inits",
    "refused checks", "spawns that do not fit", "repairs",
    "refused settings" };

static const char BAD_TERM[] = "term 0 of system 'any': its operator is 8, "
    "and there are seven";

typedef struct {
    host_t h;
    ral_module_t loaded[RAL_MOST];
    char names[RAL_MOST][48];
    uint32_t count;
    uint64_t reserved;
    char stem[32];
    uint32_t version;
    uint32_t seen[RAL_KINDS];
    uint32_t taken[RAL_KINDS];
} ral_load_t;

typedef struct {
    uint32_t kind;
    enum bridge_on_error on_error;
    int64_t spawns;
    char identity[48];
    char key;
} ral_step_t;

static uint32_t pick_kind(const ral_load_t *s, rules_rng_t *r, uint32_t i)
{
    static const uint32_t forced[4] = { RAL_BAD_INIT, RAL_NO_BACKEND,
        RAL_GOOD, RAL_BAD_INIT };

    if (i < 4)
        return (forced[i]);
    if (s->stem[0] && (i == 4 || rules_below(r, 2)))
        return (RAL_REPAIR);
    if (i == 6)
        return (RAL_BAD_KEY);
    return (i == 5 ? RAL_TOO_MANY : rules_below(r, 4));
}

/* More than the free ids, and no more than [budget] entities. */
static int64_t pick_too_many(const ral_load_t *s, rules_rng_t *r)
{
    uint32_t taken = (uint32_t)s->reserved;
    uint32_t most = taken > 61 ? 60 : taken - 1;

    return ((int64_t)(RAL_ENTITIES - 1 - s->reserved) + 3
        + rules_below(r, most));
}

static void plan(ral_load_t *s, rules_rng_t *r, uint32_t i, ral_step_t *p)
{
    uint64_t free = RAL_ENTITIES - 1 - s->reserved;

    p->kind = pick_kind(s, r, i);
    p->on_error = rules_below(r, 2) ? BRIDGE_FAIL : BRIDGE_SKIP;
    p->on_error = i == 0 ? BRIDGE_SKIP : p->on_error;
    p->on_error = i == 1 || i == 3 ? BRIDGE_FAIL : p->on_error;
    p->key = 'a' + (char)rules_below(r, 26);
    p->spawns = 4 + rules_below(r, 40);
    if (p->kind == RAL_GOOD && (uint64_t)p->spawns + 2 >= free)
        p->kind = RAL_TOO_MANY;
    if (p->kind == RAL_REPAIR && (uint64_t)p->spawns + 2 >= free)
        p->spawns = BRIDGE_NONE;
    if (p->kind == RAL_TOO_MANY)
        p->spawns = pick_too_many(s, r);
    snprintf(p->identity, sizeof(p->identity), "game:m%u@0.1.0", i);
    if (p->kind == RAL_REPAIR)
        snprintf(p->identity, sizeof(p->identity), "%s@0.%u.0", s->stem,
            ++s->version + 1);
}

static bool attempt(ral_load_t *s, const ral_step_t *p, bridge_budget_t *b)
{
    bridge_artifact_t a;
    const char key[4] = { 'q', '_', p->key, '\0' };
    const bridge_setting_t given = { .key = key, .kind = BRIDGE_INT,
        .v = { .i = 1 } };
    const char *file = p->kind == RAL_BAD_INIT ? "badterm"
        : p->kind == RAL_BAD_KEY ? "settings" : "fp-game";

    ral_state(&a, p->identity, file);
    a.cfg.on_error = p->on_error;
    a.cfg.spawns = p->spawns;
    if (p->kind == RAL_NO_BACKEND)
        a.backend = "native";
    if (p->kind == RAL_BAD_KEY) {
        a.cfg.config = "game:Settings";
        a.cfg.settings = &given;
        a.cfg.setting_count = 1;
    }
    (void)bridge_usage(s->h.w, b, nullptr);
    ral_forget();
    return (bridge_load(s->h.w, &a) == 0);
}

static bool expect_text(const ral_load_t *s, const ral_step_t *p,
    char *text, size_t room)
{
    const char *id = p->identity;

    if (s->stem[0] && strncmp(id, s->stem, strlen(s->stem)))
        snprintf(text, room, "the world has stopped: ");
    else if (p->kind == RAL_NO_BACKEND)
        snprintf(text, room, "module '%s' is refused: no backend named "
            "'native'", id);
    else if (p->kind == RAL_BAD_INIT)
        snprintf(text, room, "module '%s' did not load: %s", id, BAD_TERM);
    else if (p->kind == RAL_BAD_KEY)
        snprintf(text, room, "module '%s' did not load: its settings have a "
            "key 'q_%c', and 'game:Settings' has no field of that name", id,
            p->key);
    else if (p->kind == RAL_TOO_MANY)
        snprintf(text, room, "module '%s' did not load: its spawns of %lld "
            "do not fit under [budget] entities of %llu", id,
            (long long)p->spawns, (unsigned long long)RAL_ENTITIES);
    else
        return (true);
    return (false);
}

static bool judge_refused(ral_load_t *s, const ral_step_t *p,
    const bridge_budget_t *was, rules_try_t *t)
{
    bridge_budget_t now;
    char text[256];
    bool running = !s->stem[0];
    bool stops = running && p->on_error == BRIDGE_FAIL
        && p->kind != RAL_NO_BACKEND;

    (void)expect_text(s, p, text, sizeof(text));
    if (!ral_count(nullptr, text))
        return (kept_fail(t, "'%s' was refused without '%s': %s", p->identity,
            text, ral_find("", "did not load: ")));
    (void)bridge_usage(s->h.w, &now, nullptr);
    if (memcmp(was, &now, sizeof(now)))
        return (kept_fail(t, "the refused '%s' left a usage that is not the "
            "same", p->identity));
    if (stops)
        snprintf(s->stem, sizeof(s->stem), "%.*s",
            (int)(strchr(p->identity, '@') - p->identity), p->identity);
    if (running
        && stops != (ral_count(nullptr, "failed and its on_error is fail") > 0))
        return (kept_fail(t, "the refused '%s' stopped the world: %d, and the "
            "rule says %d", p->identity, !stops, stops));
    return (ral_list(s->h.w, s->loaded, s->count, t));
}

static bool judge_loaded(ral_load_t *s, const ral_step_t *p, rules_try_t *t)
{
    bool repair = s->stem[0] != '\0';
    char text[160];

    snprintf(text, sizeof(text), "the world runs again: module '%s' is back",
        p->identity);
    if (ral_count(nullptr, text) != (repair ? 1u : 0u))
        return (kept_fail(t, "'%s' loaded, and '%s' was said %u times",
            p->identity, text, ral_count(nullptr, text)));
    snprintf(s->names[s->count], sizeof(s->names[0]), "%s", p->identity);
    s->loaded[s->count] = (ral_module_t){ s->names[s->count],
        BRIDGE_RUNNING };
    s->count++;
    s->reserved += p->spawns > 0 ? (uint64_t)p->spawns : 0;
    s->stem[0] = '\0';
    if (ral_frame(s->h.w))
        return (kept_fail(t, "a frame after '%s' was refused", p->identity));
    return (ral_list(s->h.w, s->loaded, s->count, t));
}

static bool step(ral_load_t *s, rules_rng_t *r, uint32_t i, rules_try_t *t)
{
    ral_step_t p;
    bridge_budget_t was;
    char text[256];
    bool loads;
    bool did;

    plan(s, r, i, &p);
    loads = expect_text(s, &p, text, sizeof(text));
    did = attempt(s, &p, &was);
    s->seen[p.kind]++;
    if (did != loads)
        return (kept_fail(t, "step %u: '%s' of kind %u loaded: %d, and the "
            "rule says %d: %s", i, p.identity, p.kind, did, loads,
            ral_last_error()));
    if (!did)
        return (judge_refused(s, &p, &was, t));
    return (judge_loaded(s, &p, t));
}

bool rules_load(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0x10adull };
    static ral_load_t s;
    uint32_t seen[RAL_KINDS] = {};
    bool ok = true;

    for (uint32_t trial = 0; ok && trial < 6; trial++) {
        s = (ral_load_t){};
        ral_init(&s.h);
        s.h.cfg.budget.entities = RAL_ENTITIES;
        ok = ral_create(&s.h, t);
        for (uint32_t i = 0; ok && i < RAL_STEPS; i++)
            ok = step(&s, &r, i, t);
        ral_close(&s.h);
        for (uint32_t k = 0; k < RAL_KINDS; k++)
            seen[k] += s.seen[k];
        if (!ok)
            printf("load: seed %llu: trial %u failed\n",
                (unsigned long long)t->seed, trial);
    }
    if (ok)
        ral_reach("load", t, KINDS, seen, RAL_KINDS);
    return (ok && !t->why[0]);
}
