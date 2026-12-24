/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_reload.h"

static bool open_world(reload_world_t *s, rules_try_t *t, rules_rng_t *r)
{
    s->w = (plan_world_t){};
    s->loaded = false;
    s->x.tag = false;
    s->x.on_enum = false;
    relay_make(&s->x.now, r);
    if (!plan_open(&s->w) && !reload_load(s, &s->x.now, nullptr, 0)
        && reload_write_rows(s, r))
        return (true);
    snprintf(t->why, sizeof(t->why), "no world: %s", plan_heard.error);
    return (false);
}

/*
** A reload lays each row of a changed component out again, and refuses a
** loss that the reload does not state: docs/extern/bridge_abi.h.md, Reload.
** Each seed refuses 2 reloads that lose a field of a nested struct, 2 that
** change a type another module holds, then takes 1 that states its loss.
** The flag lie claims that the first refusal keeps no row.
*/
bool rules_reload(rules_try_t *t)
{
    static reload_world_t s;
    rules_rng_t r = { t->seed ^ 0x7f4a7c159e3779b9ull };
    bool ok = open_world(&s, t, &r);

    s.reached[0] = 0;
    s.reached[1] = 0;
    s.reached[2] = 0;
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = reload_lose_nested(&s, t, &r) && reload_hold(&s, t, &r);
    ok = ok && reload_state_loss(&s, t, &r);
    if (ok && t->flag && !strcmp(t->flag, "lie"))
        snprintf(t->why, sizeof(t->why), "lie: the rule claims no row");
    plan_close(&s.w);
    printf("reload: seed %llu: reached nested-field-removed %u, "
        "held-by-another-module %u, loss-stated %u\n",
        (unsigned long long)t->seed, s.reached[0], s.reached[1],
        s.reached[2]);
    return (ok && !t->why[0] && s.reached[0] && s.reached[1]
        && s.reached[2]);
}
