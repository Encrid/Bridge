/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rules_posed.h"

static const char STEM[] = "game:fp@";

/* The record that refuses the module, with a reason of the docs. */
void posed_say(posed_t *p, const char *format, ...)
{
    char reason[PLAN_LINE];
    va_list args;

    va_start(args, format);
    vsnprintf(reason, sizeof(reason), format, args);
    va_end(args);
    snprintf(p->says, sizeof(p->says), "module '%s' is refused: %.250s",
        p->a.cfg.identity, reason);
}

/* An identity of any length, up to the most that it can have. */
static void draw_identity(posed_t *p)
{
    const uint32_t from = (uint32_t)strlen(STEM);
    const uint32_t most = BRIDGE_IDENTITY_MOST - from;
    const uint32_t len = rules_below(&p->r, 3) ? 1 + rules_below(&p->r,
        most) : most;

    memcpy(p->id, STEM, from);
    for (uint32_t i = 0; i < len; i++)
        p->id[from + i] = "0123456789.-"[rules_below(&p->r, 12)];
    p->id[from + len] = '\0';
    p->a.cfg.identity = p->id;
}

/* Each limit is a number or none, and each amount too. */
static void draw_good(posed_t *p)
{
    bridge_module_config_t *c = &p->a.cfg;
    int64_t *const limits[7] = { &c->max_system_failures, &c->work_limit,
        &c->memory_limit, &c->element_limit, &c->init_timeout,
        &c->reload_timeout, &c->shutdown_timeout };

    host_state_guarded(&p->a, STEM, "ok");
    draw_identity(p);
    for (uint32_t i = 0; i < 7; i++)
        if (rules_below(&p->r, 2))
            *limits[i] = BRIDGE_NO_LIMIT;
        else if (*limits[i] <= 0)
            *limits[i] = i ? 2000 * HOST_MS : 1;
    c->on_error = BRIDGE_SKIP;
    c->reloadable = BRIDGE_TRUE;
    c->hot_reload = BRIDGE_TRUE;
    c->pinned = rules_below(&p->r, 2) ? BRIDGE_TRUE : BRIDGE_FALSE;
    c->log_level = (uint8_t)(1 + rules_below(&p->r, 7));
    c->log_ring = rules_below(&p->r, 2) ? 32 : 32 + rules_below(&p->r, 999);
    c->spawns = BRIDGE_NONE;
    c->changes = rules_below(&p->r, 2) ? BRIDGE_NONE : 1 << 12;
    c->persistent = BRIDGE_NONE;
    c->loss_count = BRIDGE_NONE;
    c->config = BRIDGE_NO_CONFIG;
    posed_draw_settings(p);
    posed_size_scratch(p);
}

static int offer(posed_t *p, bool again)
{
    int got;

    plan_forget();
    got = again ? bridge_reload(p->h.w, &p->a, 1) : bridge_load(p->h.w,
        &p->a);
    if (!got)
        snprintf(p->has, sizeof(p->has), "%s", p->id);
    return (got);
}

/* Loads the module or takes it away, as the next fault needs it. */
static bool prepare(posed_t *p, bool loaded, rules_try_t *t)
{
    if (p->loaded == loaded)
        return (true);
    p->loaded = loaded;
    if (!loaded)
        return (!bridge_unload(p->h.w, p->has) || kept_fail(t, "no unload: %s",
            plan_heard.error));
    draw_good(p);
    if (!offer(p, false) && !bridge_run_phase(p->h.w, "update"))
        return (true);
    return (kept_fail(t, "a good config is refused: %s", plan_heard.error));
}

static bool try_fault(posed_t *p, const posed_fault_t *f, uint32_t n,
    rules_try_t *t)
{
    const bool again = f->mode == POSED_ANY && (t->seed + n) % 2;
    const bool loaded = again || f->mode == POSED_BESIDE;
    int got;

    if (!prepare(p, loaded, t))
        return (false);
    draw_good(p);
    f->spoil(p);
    if (p->deaf)
        p->says[0] = '\0';
    got = offer(p, again);
    if (got == 1 && !strcmp(plan_heard.error, p->says)
        && bridge_list_modules(p->h.w, nullptr, 0) == loaded)
        return (true);
    return (kept_fail(t, "fault %u: the %s gives %d and says \"%s\", and not "
        "\"%s\"", n, again ? "reload" : "load", got, plan_heard.error,
        p->says));
}

/* A good config is taken in a reload too. */
static bool try_good(posed_t *p, rules_try_t *t)
{
    if (!prepare(p, true, t))
        return (false);
    draw_good(p);
    return ((!offer(p, true) && !bridge_run_phase(p->h.w, "update"))
        || kept_fail(t, "a reload with a good config is refused: %s",
        plan_heard.error));
}

bool rules_posed(rules_try_t *t)
{
    static uint32_t (*const TABLES[3])(const posed_fault_t **)
        = { posed_config_faults, posed_number_faults, posed_setting_faults };
    static posed_t p;
    const posed_fault_t *faults;
    uint32_t n = 0;
    bool ok;

    p = (posed_t){ .r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0xb0b0ull },
        .seed = (uint32_t)t->seed,
        .deaf = t->flag && !strcmp(t->flag, "deaf") };
    host_init(&p.h, 0, nullptr);
    p.h.cfg.budget.modules = 1;
    p.h.w = bridge_create(&p.h.cfg, plan_hear, nullptr);
    ok = p.h.w || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < 3; i++) {
        const uint32_t count = TABLES[i](&faults);

        for (uint32_t k = 0; ok && k < count; k++)
            ok = try_fault(&p, &faults[k], n++, t);
        ok = ok && try_good(&p, t);
    }
    if (p.h.w)
        (void)bridge_destroy(p.h.w);
    printf("posed: seed %llu: %u faults of a config\n",
        (unsigned long long)t->seed, n);
    return (ok);
}
