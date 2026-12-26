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
** The rule of used up columns: the mover spawns 1000 entities of
** game:Position, and gives the odd ones game:Marked too, so 1500 changes.
** An entity takes all its changes or none. When [budget] columns has room
** for all, the mover counts 1000 rows and nothing is said. When it has not,
** the world goes on, the mover counts fewer rows, and 1 record states the
** changes not applied: at least 1 for each entity left out, at most 2.
*/

static const char MOVER[] = "game:mover@0.1.0";

enum { RAL_ROOM, RAL_SHORT, RAL_KINDS };

static const char *const KINDS[RAL_KINDS] = { "columns with room",
    "columns used up" };

static bool trial(rules_rng_t *r, uint32_t n, rules_try_t *t, uint32_t *seen)
{
    uint64_t columns = n % 2 ? 3072 + 8 * rules_below(r, 640) : 1u << 20;
    char text[128];
    bridge_artifact_t a;
    uint32_t arg[2] = {};
    uint64_t left;
    host_t h;

    ral_init(&h);
    h.cfg.budget.columns = columns;
    if (!ral_create(&h, t))
        return (false);
    ral_state(&a, MOVER, "mover");
    a.cfg.spawns = 1024;
    if (bridge_load(h.w, &a) || ral_frame(h.w)) {
        ral_close(&h);
        return (ral_why(t, "the mover did not run: %s", ral_last_error()));
    }
    (void)ral_logs(MOVER, "moved", UINT32_MAX, arg);
    snprintf(text, sizeof(text), "module '%s': [budget] columns of ", MOVER);
    left = strtoull(ral_find(MOVER, "changes it asked: "), nullptr, 10);
    ral_close(&h);
    seen[arg[1] < 1000 ? RAL_SHORT : RAL_ROOM]++;
    if (arg[1] == 1000 && !ral_count(MOVER, text))
        return (true);
    if (arg[1] < 1000 && left >= 1000 - arg[1] && left <= 2 * (1000 - arg[1])
        && ral_count(MOVER, text) == 1)
        return (true);
    return (ral_why(t, "columns of %llu gave %u rows and %llu changes not "
        "applied, said %u times", (unsigned long long)columns, arg[1],
        (unsigned long long)left, ral_count(MOVER, text)));
}

bool rules_columns(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0xc01ull };
    uint32_t seen[RAL_KINDS] = {};
    bool ok = true;

    for (uint32_t n = 0; ok && n < 4; n++)
        ok = trial(&r, n, t, seen);
    if (ok)
        ral_reach("columns", t, KINDS, seen, RAL_KINDS);
    return (ok && !t->why[0]);
}
