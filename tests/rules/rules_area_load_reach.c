/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_area_load.h"

/*
** The rule of the reach of an offset: bridge_create refuses a budget of
** entities, persistent or columns past what an offset of 32 bits reaches,
** with the text of that key, and creates the world of each value that it
** reaches and that the memory holds.
*/

enum { RAL_ENTITIES, RAL_PERSISTENT, RAL_COLUMNS, RAL_FITS, RAL_KINDS };

static const char *const KEYS[3] = { "entities", "persistent", "columns" };

static const char *const KINDS[RAL_KINDS] = { "entities past 32 bits",
    "persistent past 32 bits", "columns past 32 bits", "worlds in reach" };

static bool trial(rules_rng_t *r, uint32_t n, rules_try_t *t, uint32_t *seen)
{
    uint32_t key = n % 4;
    uint64_t far = (1ull << (36 + rules_below(r, 5))) + 8 * rules_below(r, 64);
    char text[160];
    host_t h;
    bool made;

    ral_init(&h);
    if (key == RAL_ENTITIES)
        h.cfg.budget.entities = far;
    if (key == RAL_PERSISTENT)
        h.cfg.budget.persistent = far;
    if (key == RAL_COLUMNS)
        h.cfg.budget.columns = far;
    if (key == RAL_FITS)
        h.cfg.budget.entities = 1024 + 8 * rules_below(r, 512);
    ral_forget();
    h.w = bridge_create(&h.cfg, h.sink, nullptr);
    made = h.w != nullptr;
    ral_close(&h);
    seen[key]++;
    if (key == RAL_FITS)
        return (made || ral_why(t, "a world in reach was refused: %s",
            ral_last_error()));
    snprintf(text, sizeof(text), "[budget] %s of %llu is more than an "
        "offset of 32 bits can reach", KEYS[key], (unsigned long long)far);
    if (made || !ral_count(nullptr, text))
        return (ral_why(t, "a %s of %llu gave a world %d, without '%s': %s",
            KEYS[key], (unsigned long long)far, made, text,
            ral_last_error()));
    return (true);
}

bool rules_reach(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0x3232ull };
    uint32_t seen[RAL_KINDS] = {};
    bool ok = true;

    for (uint32_t n = 0; ok && n < 8; n++)
        ok = trial(&r, n, t, seen);
    if (ok)
        ral_reach("reach", t, KINDS, seen, RAL_KINDS);
    return (ok && !t->why[0]);
}
