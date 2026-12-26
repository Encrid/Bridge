/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_world.h"

static const char WORLD_OK[] = "test:ok@0.1.0";

static const char *const WAYS[4] = { "a world with no sink",
    "a module with no backend", "a module with no identity",
    "a module that loads" };
static uint32_t reached[4];

static bool try_sinkless(world_run_t *a)
{
    bridge_world_t *w = bridge_create(&a->h.cfg, nullptr, nullptr);
    const bool made = w != nullptr;

    if (made)
        (void)bridge_destroy(w);
    a->reached[0]++;
    if (made == a->swap)
        return (true);
    return (world_fail(a->t, "a world with no sink was %s", made ? "made"
        : "refused"));
}

static bool try_refused(world_run_t *a, const bridge_artifact_t *art,
    const char *why, uint32_t kind)
{
    int before = bridge_list_modules(a->h.w, nullptr, 0);

    a->reached[kind]++;
    world_forget();
    if (!bridge_load(a->h.w, art))
        return (world_fail(a->t, "a load that must be refused loaded: %s",
            why));
    if (!strstr(world_heard(), why))
        return (world_fail(a->t, "refused, and not with '%s': %s", why,
            world_heard()));
    if (bridge_list_modules(a->h.w, nullptr, 0) != before)
        return (world_fail(a->t, "a refused load changed the modules"));
    return (true);
}

static bool try_named(world_run_t *a)
{
    bridge_artifact_t art;
    char name[24] = "nb";
    char why[64];
    bool ok;

    world_put_text(name + 2, &a->r, 1, 12);
    snprintf(why, sizeof(why), "no backend named '%s'", name);
    host_state_guarded(&art, WORLD_OK, "ok");
    art.backend = name;
    ok = try_refused(a, &art, why, 1);
    art.backend = "guarded";
    art.cfg.identity = "";
    ok = ok && try_refused(a, &art, "a module with no identity is refused",
        2);
    art.cfg.identity = nullptr;
    return (ok && try_refused(a, &art, "a module with no identity is "
        "refused", 2));
}

static bool try_loaded(world_run_t *a)
{
    bridge_artifact_t art;

    host_state_guarded(&art, WORLD_OK, "ok");
    a->reached[3]++;
    if (!bridge_load(a->h.w, &art))
        return (true);
    return (world_fail(a->t, "the module did not load: %s", world_heard()));
}

bool rules_create(rules_try_t *t)
{
    world_run_t a = { .t = t, .r = { t->seed * 0x9e3779b97f4a7c15ull + 5 } };
    bool ok;

    a.swap = t->flag && !strcmp(t->flag, "swap");
    world_set_host(&a.h);
    a.h.cfg.threads = 1 + (uint32_t)(t->seed % 4);
    a.h.cfg.budget.entities = 1024u << rules_below(&a.r, 3);
    ok = try_sinkless(&a);
    a.h.w = ok ? bridge_create(&a.h.cfg, a.h.sink, nullptr) : nullptr;
    if (ok && !a.h.w)
        ok = world_fail(t, "no world: %s", world_heard());
    ok = ok && try_named(&a) && try_loaded(&a);
    if (a.h.w)
        (void)bridge_destroy(a.h.w);
    for (uint32_t k = 0; k < 4; k++)
        rules_need(WAYS[k], reached[k] += a.reached[k]);
    return (ok);
}
