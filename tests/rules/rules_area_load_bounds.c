/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_load.h"

/*
** The rule of the limits and amounts of a module: each limit takes a
** positive value or BRIDGE_NO_LIMIT, and each amount a positive value or
** BRIDGE_NONE. A config with each one so loads, BRIDGE_NO_LIMIT for every
** limit too. A config with exactly 1 other value of 0 or less is refused
** with the text of that field, and the world keeps no module.
*/

constexpr uint32_t RAL_FIELDS = 11;
constexpr uint32_t RAL_LIMITS = 7;
constexpr uint32_t RAL_TEXT = 160;
constexpr uint32_t RAL_REST = 12;

static const char *const NAMES[RAL_FIELDS] = { "max_system_failures",
    "work_limit", "memory_limit", "element_limit", "init_timeout",
    "reload_timeout", "shutdown_timeout", "spawns", "persistent", "changes",
    "loss_count" };

static const int64_t GOOD[RAL_FIELDS] = { 3, 10'000'000, 16 << 20, 1 << 16,
    2000 * HOST_MS, 2000 * HOST_MS, 2000 * HOST_MS, 8, 64, 1 << 20,
    BRIDGE_NONE };

enum { RAL_ALL_NONE, RAL_VALID, RAL_LIMIT, RAL_AMOUNT, RAL_KINDS };

static const char *const KINDS[RAL_KINDS] = { "configs of no limit at all",
    "valid configs", "faults of a limit", "faults of an amount" };

static int64_t *field(bridge_module_config_t *c, uint32_t i)
{
    int64_t *at[RAL_FIELDS] = { &c->max_system_failures, &c->work_limit,
        &c->memory_limit, &c->element_limit, &c->init_timeout,
        &c->reload_timeout, &c->shutdown_timeout, &c->spawns,
        &c->persistent, &c->changes, &c->loss_count };

    return (at[i]);
}

static int64_t own_none(uint32_t i)
{
    return (i < RAL_LIMITS ? BRIDGE_NO_LIMIT : BRIDGE_NONE);
}

/* The field that is bad, or RAL_FIELDS. The first 4 trials reach each kind. */
static uint32_t pick_bad(uint64_t seed, uint32_t n)
{
    if (n < 2)
        return (RAL_FIELDS);
    if (n == 2)
        return ((uint32_t)(seed % RAL_LIMITS));
    if (n == 3)
        return (RAL_LIMITS + (uint32_t)(seed % (RAL_FIELDS - RAL_LIMITS)));
    return ((uint32_t)((seed * RAL_REST + n) % (RAL_FIELDS + 3)));
}

/* Gives a field a bad value: 0, the word of the other kind, or a lower one. */
static void spoil(rules_rng_t *r, uint32_t bad, int64_t *value, char *text)
{
    int64_t values[3] = { 0, own_none(bad) == BRIDGE_NONE ? BRIDGE_NO_LIMIT
        : BRIDGE_NONE, -3 - (int64_t)rules_below(r, 7) };

    *value = values[rules_below(r, 3)];
    if (!*value)
        snprintf(text, RAL_TEXT, "%s is unset", NAMES[bad]);
    else
        snprintf(text, RAL_TEXT, "%s is %lld, which is neither %s", NAMES[bad],
            (long long)*value, bad < RAL_LIMITS ? "a limit nor "
            "BRIDGE_NO_LIMIT" : "an amount nor BRIDGE_NONE");
}

static bool trial(rules_rng_t *r, uint32_t n, rules_try_t *t, uint32_t *seen)
{
    uint32_t bad = pick_bad(t->seed, n);
    bridge_artifact_t a;
    char text[RAL_TEXT];
    host_t h;
    int rc;

    ral_state(&a, "game:fp@0.1.0", "fp");
    for (uint32_t i = 0; i < RAL_FIELDS; i++)
        *field(&a.cfg, i) = n == 0 || rules_below(r, 2) ? own_none(i)
            : GOOD[i];
    if (bad < RAL_FIELDS)
        spoil(r, bad, field(&a.cfg, bad), text);
    ral_init(&h);
    if (!ral_create(&h, t))
        return (false);
    rc = bridge_load(h.w, &a);
    if (rc != (bad < RAL_FIELDS ? 1 : 0))
        (void)ral_why(t, "trial %u: the load gave %d with field %u bad: %s",
            n, rc, bad, ral_last_error());
    else if (bad < RAL_FIELDS && (!ral_count(nullptr, text)
        || bridge_list_modules(h.w, nullptr, 0)))
        (void)ral_why(t, "trial %u: the refusal lacks '%s': %s", n, text,
            ral_last_error());
    ral_close(&h);
    seen[n == 0 ? RAL_ALL_NONE : RAL_VALID] += bad >= RAL_FIELDS;
    seen[bad < RAL_LIMITS ? RAL_LIMIT : RAL_AMOUNT] += bad < RAL_FIELDS;
    return (!t->why[0]);
}

bool rules_bounds(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0xb0b0ull };
    uint32_t seen[RAL_KINDS] = {};
    bool ok = true;

    for (uint32_t n = 0; ok && n < 4 + RAL_REST; n++)
        ok = trial(&r, n, t, seen);
    if (ok)
        ral_reach("bounds", t, KINDS, seen, RAL_KINDS);
    return (!t->why[0]);
}
