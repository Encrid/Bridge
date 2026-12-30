/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_area_load.h"

/*
** The rule of a budget at its edge: a world whose budget holds exactly what
** a module needs loads it, and a world with 1 less refuses it with the text
** of that budget, and keeps no module. A probe world with room to spare
** gives what the module needs: the types, systems and terms of
** bridge_usage, and the bytes that the refusal of a small spans or columns
** states. The module and a module loaded before it are drawn.
*/

enum { RAL_TYPES, RAL_SYSTEMS, RAL_TERMS, RAL_SPANS, RAL_SINGLETON,
    RAL_KINDS };

static const char *const KINDS[RAL_KINDS] = { "[budget] types",
    "[budget] systems", "[budget] terms", "spans", "singleton columns" };

static const char *const ROSTER[2] = { "game:Position", "game:Roster" };

static const bridge_setting_t SETTINGS[10] = {
    { .key = "vsync", .kind = BRIDGE_BOOL, .v = { .b = true } },
    { .key = "width", .kind = BRIDGE_INT, .v = { .i = 1280 } },
    { .key = "scale", .kind = BRIDGE_FLOAT, .v = { .f = 1.5 } },
    { .key = "mode", .kind = BRIDGE_STRING, .v = { .s = "ADAPTIVE" } },
    { .key = "title", .kind = BRIDGE_STRING, .v = { .s = "hello" } },
    { .key = "path", .kind = BRIDGE_STRING,
        .v = { .s = "some/long/path.cfg" } },
    { .key = "small", .kind = BRIDGE_INT, .v = { .i = 7 } },
    { .key = "flags", .kind = BRIDGE_INT, .v = { .i = 3 } },
    { .key = "ratio", .kind = BRIDGE_INT, .v = { .i = 3 } },
    { .key = "big", .kind = BRIDGE_INT, .v = { .i = 8'589'934'592ll } }
};

typedef struct {
    uint32_t kind;
    uint32_t module;
    bool before;
    uint64_t need;
    uint32_t spans;
} ral_plan_t;

static void state(bridge_artifact_t *a, const ral_plan_t *p)
{
    static const char *const ids[4] = { "game:ticker@0.1.0",
        "view:counter@0.1.0", "game:twostep@0.1.0", "game:settings@0.1.0" };
    static const char *const files[4] = { "ticker", "counter", "twostep",
        "settings" };

    ral_state(a, ids[p->module], files[p->module]);
    a->cfg.spawns = p->module == 1 ? BRIDGE_NONE : 32;
    a->cfg.read = p->module == 1 ? ROSTER : nullptr;
    a->cfg.read_count = p->module == 1 ? 2 : 0;
    a->cfg.spans = p->spans ? p->spans : a->cfg.spans;
    if (p->module != 3)
        return;
    a->cfg.config = "game:Settings";
    a->cfg.settings = SETTINGS;
    a->cfg.setting_count = 10;
    a->cfg.persistent = 64;
}

/* Opens a world of one budget edited, loads the module, and gives its rc. */
static int try_load(const ral_plan_t *p, uint64_t value, rules_try_t *t,
    bridge_budget_t *used)
{
    bridge_artifact_t a;
    host_t h;
    int rc = -1;

    ral_init(&h);
    h.cfg.budget.types = 64;
    h.cfg.budget.systems = 128;
    h.cfg.budget.terms = 8;
    if (p->kind == RAL_TYPES && value)
        h.cfg.budget.types = (uint32_t)value;
    if (p->kind == RAL_SYSTEMS && value)
        h.cfg.budget.systems = (uint32_t)value;
    if (p->kind == RAL_TERMS && value)
        h.cfg.budget.terms = (uint32_t)value;
    if (p->kind == RAL_SINGLETON && value)
        h.cfg.budget.columns = value;
    if (ral_create(&h, t)) {
        ral_state(&a, "game:fp@0.1.0", "fp-game");
        rc = p->before ? bridge_load(h.w, &a) : 0;
        state(&a, p);
        rc = rc ? -1 : bridge_load(h.w, &a);
        if (used)
            (void)bridge_usage(h.w, used, nullptr);
        if (rc == 1 && bridge_list_modules(h.w, nullptr, 0) != p->before)
            rc = 2;
    }
    ral_close(&h);
    return (rc);
}

static uint64_t parse_after(const char *key)
{
    const char *at = strstr(ral_last_error(), key);

    return (at ? strtoull(at + strlen(key), nullptr, 10) : 0);
}

/* What the module needs, from a probe world. */
static bool probe(ral_plan_t *p, rules_try_t *t)
{
    bridge_budget_t used = {};
    ral_plan_t small = *p;

    if (p->kind == RAL_SPANS) {
        small.spans = 8;
        while (try_load(&small, 0, t, nullptr) == 1 && small.spans > p->need) {
            p->need = small.spans;
            small.spans = (uint32_t)parse_after("which with its queries is ");
        }
        p->need = small.spans;
    } else if (p->kind == RAL_SINGLETON) {
        (void)try_load(&small, 16, t, nullptr);
        p->need = parse_after("has no room for its ");
    } else if (try_load(p, 0, t, &used) == 0) {
        p->need = p->kind == RAL_TYPES ? used.types : used.systems;
        p->need = p->kind == RAL_TERMS ? used.terms : p->need;
    }
    if (p->need >= 2)
        return (true);
    return (kept_fail(t, "the probe of kind %u gave a need of %llu: %s",
        p->kind, (unsigned long long)p->need, ral_last_error()));
}

static void expect(const ral_plan_t *p, char *text, size_t room)
{
    unsigned long long less = p->need - 1;

    if (p->kind == RAL_TYPES)
        snprintf(text, room, "is one more than [budget] types of %llu", less);
    if (p->kind == RAL_SYSTEMS)
        snprintf(text, room, "it registers one more than [budget] systems of "
            "%llu", less);
    if (p->kind == RAL_TERMS)
        snprintf(text, room, "asks for %llu terms, which is more than "
            "[budget] terms of %llu", less + 1, less);
    if (p->kind == RAL_SPANS)
        snprintf(text, room, "its spans of %llu bytes do not hold a "
            "column_base", less - 7);
    if (p->kind == RAL_SINGLETON)
        snprintf(text, room, "is a singleton, and [budget] columns of %llu "
            "bytes has no room for its %llu bytes", less - 7, less + 1);
}

static bool edge(ral_plan_t *p, rules_try_t *t)
{
    ral_plan_t fits = *p;
    ral_plan_t short_of = *p;
    uint64_t enough = p->kind == RAL_SINGLETON ? 0 : p->need;
    uint64_t less = p->kind >= RAL_SPANS ? p->need - 8 : p->need - 1;
    char text[256];
    int rc;

    fits.spans = p->kind == RAL_SPANS ? (uint32_t)p->need : 0;
    short_of.spans = p->kind == RAL_SPANS ? (uint32_t)less : 0;
    rc = try_load(&fits, enough, t, nullptr);
    if (rc != 0)
        return (kept_fail(t, "kind %u at its need of %llu gave %d: %s",
            p->kind, (unsigned long long)p->need, rc, ral_last_error()));
    rc = try_load(&short_of, less, t, nullptr);
    expect(p, text, sizeof(text));
    if (rc != 1 || !ral_count(nullptr, text))
        return (kept_fail(t, "kind %u at %llu gave %d without '%s': %s",
            p->kind, (unsigned long long)less, rc, text, ral_last_error()));
    return (true);
}

bool rules_budget(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0xb0d9ull };
    static const uint32_t pick[RAL_KINDS][2] = { { 0, 1 }, { 2, 1 }, { 1, 1 },
        { 0, 2 }, { 3, 3 } };
    uint32_t seen[RAL_KINDS] = {};
    ral_plan_t p;
    bool ok = true;

    for (uint32_t i = 0; ok && i < RAL_KINDS * 2; i++) {
        p = (ral_plan_t){ .kind = i % RAL_KINDS };
        p.module = pick[p.kind][rules_below(&r, 2)];
        p.before = p.kind != RAL_SINGLETON && rules_below(&r, 2);
        ok = probe(&p, t) && edge(&p, t);
        seen[p.kind] += ok;
        if (!ok)
            printf("budget: seed %llu: trial %u: kind %u, module %u, before "
                "%d, need %llu\n", (unsigned long long)t->seed, i, p.kind,
                p.module, p.before, (unsigned long long)p.need);
    }
    if (ok)
        ral_reach("budget", t, KINDS, seen, RAL_KINDS);
    return (ok && !t->why[0]);
}
