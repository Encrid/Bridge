/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_area_load.h"

/*
** The rule of an end: each module's shutdown runs once. An unload runs it
** for the module that goes, and bridge_destroy runs it for each module that
** is still loaded, and for no module that went before.
*/

constexpr uint32_t RAL_TICKERS = 4;

/* The tickers all write game:Tick, so each 2 of them have an order. */
static const bridge_order_t ORDER[6] = {
    { "game:t0:advance", "game:t1:advance" },
    { "game:t0:advance", "game:t2:advance" },
    { "game:t0:advance", "game:t3:advance" },
    { "game:t1:advance", "game:t2:advance" },
    { "game:t1:advance", "game:t3:advance" },
    { "game:t2:advance", "game:t3:advance" }
};

enum { RAL_GONE, RAL_ENDED, RAL_KINDS };

static const char *const KINDS[RAL_KINDS] = { "shutdowns by an unload",
    "shutdowns by bridge_destroy" };

static bool end_all(rules_rng_t *r, rules_try_t *t, uint32_t *seen)
{
    char ids[RAL_TICKERS][32];
    uint32_t steps[RAL_TICKERS];
    uint32_t n = 2 + rules_below(r, RAL_TICKERS - 1);
    bridge_artifact_t a;
    uint32_t arg[2];
    host_t h;

    ral_init(&h);
    h.cfg.order = ORDER;
    h.cfg.order_count = 6;
    if (!ral_create(&h, t))
        return (false);
    for (uint32_t i = 0; i < n; i++) {
        snprintf(ids[i], sizeof(ids[i]), "game:t%u@0.1.0", i);
        steps[i] = rules_below(r, 2) ? 10 : 1;
        ral_state(&a, ids[i], steps[i] == 10 ? "ticker-ten" : "ticker");
        a.cfg.spawns = 8;
        if (bridge_load(h.w, &a)) {
            ral_close(&h);
            return (ral_why(t, "'%s' was refused: %s", ids[i],
                ral_last_error()));
        }
    }
    (void)ral_frame(h.w);
    for (uint32_t i = 0; i < n; i++) {
        if (rules_below(r, 3))
            continue;
        seen[RAL_GONE]++;
        if (bridge_unload(h.w, ids[i]) || ral_logs(ids[i], "shutdown", 0,
            nullptr) != 1)
            (void)ral_why(t, "the unload of '%s' did not shut it down once",
                ids[i]);
    }
    seen[RAL_ENDED] += n;
    if (bridge_destroy(h.w))
        return (ral_why(t, "bridge_destroy was refused"));
    for (uint32_t i = 0; i < n; i++)
        if (ral_logs(ids[i], "shutdown", 0, arg) != 1 || arg[0] != steps[i])
            return (ral_why(t, "'%s' was shut down %u times", ids[i],
                ral_logs(ids[i], "shutdown", 0, nullptr)));
    return (!t->why[0]);
}

bool rules_destroy(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0xde57ull };
    uint32_t seen[RAL_KINDS] = {};
    bool ok = true;

    for (uint32_t i = 0; ok && i < 6; i++)
        ok = end_all(&r, t, seen);
    seen[RAL_ENDED] -= seen[RAL_GONE];
    if (ok)
        ral_reach("destroy", t, KINDS, seen, RAL_KINDS);
    return (ok && !t->why[0]);
}
