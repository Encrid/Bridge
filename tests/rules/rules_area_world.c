/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_area_world.h"
#include "rules_cuts.h"
#include "rules_filled.h"
#include "rules_kept.h"
#include "rules_posed.h"
#include "rules_worded.h"

static const rules_entry_t WORLD_RULES[] = {
    { "settings", rules_settings },
    { "filled", rules_filled },
    { "log", rules_log },
    { "posed", rules_posed },
    { "worded", rules_worded },
    { "deployed", rules_deployed },
    { "entered", rules_entered },
    { "backed", rules_backed },
    { "mapped", rules_mapped },
    { "listed", rules_listed },
    { "stated", rules_stated },
    { "slices", rules_slices },
    { "cuts-first", rules_cuts_first },
    { "cuts-second", rules_cuts_second },
    { "cuts-third", rules_cuts_third },
    { "cuts-fourth", rules_cuts_fourth },
    { "cuts-fifth", rules_cuts_fifth },
    { "cuts-sixth", rules_cuts_sixth },
    { "guarded", rules_guarded },
    { "fenced", rules_fenced },
    { "hedged", rules_hedged },
    { "railed", rules_railed },
    { "fronted", rules_fronted },
    { "banked", rules_banked },
    { "walled", rules_walled },
    { "moated", rules_moated },
    { "gated", rules_gated }
};

uint32_t rules_area_world(const rules_entry_t **rules)
{
    *rules = WORLD_RULES;
    return ((uint32_t)(sizeof(WORLD_RULES) / sizeof(*WORLD_RULES)));
}

void world_set_host(host_t *h)
{
    host_init(h);
    h->cfg.backend_count = 1;
    h->sink = world_hear;
    world_forget();
}

bool world_alone(world_run_t *a, world_table_t *t, uint32_t kind,
    int64_t heap)
{
    host_t h;
    bridge_world_t *kept = a->h.w;
    bool ok;

    world_set_host(&h);
    h.cfg.budget.heap = heap;
    a->h.w = bridge_create(&h.cfg, h.sink, nullptr);
    ok = a->h.w ? world_try(a, t, kind) : kept_fail(a->t, "%s: no world: "
        "%s", WORLD_KIND[kind], world_heard());
    if (a->h.w)
        (void)bridge_destroy(a->h.w);
    a->h.w = kept;
    return (ok);
}
