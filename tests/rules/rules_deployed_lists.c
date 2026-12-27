/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_deployed.h"

static void break_backend(deployed_t *d)
{
    bridge_backend_t *b = d->h.backends;

    switch (rules_below(&d->r, 5)) {
        case 0:
            d->h.cfg.backend_count = 0;
            deployed_say(d, "the deployment configures no backend, and a "
                "module is run by one");
            break;
        case 1:
            b[1].name = nullptr;
            deployed_say(d, "backend 1 has no name");
            break;
        case 2:
            b[0].library = nullptr;
            deployed_say(d, "backend 0 has no library");
            break;
        case 3:
            b[1].name = b[0].name;
            deployed_say(d, "backend '%s' is named twice", b[0].name);
            break;
        default:
            b[1].library = "no/such/library";
            deployed_say(d, "backend '%s': cannot open backend library "
                "'no/such/library'", b[1].name);
            break;
    }
}

static void break_phase(deployed_t *d)
{
    bridge_config_t *c = &d->h.cfg;
    const uint32_t k = rules_below(&d->r, c->phase_count);

    switch (rules_below(&d->r, 4)) {
        case 0:
            c->phase_count = 0;
            deployed_say(d, "the deployment declares no phase, and there is "
                "none of Bridge's to run");
            break;
        case 1:
            c->phase_count = DEPLOYED_PHASES;
            d->phase[1 + k % 2] = d->phase[0];
            deployed_say(d, "phase '%s' is named twice", d->phase[0]);
            break;
        default:
            d->phase[k] = rules_below(&d->r, 2) ? "" : nullptr;
            deployed_say(d, "phase %u has no name", k);
            break;
    }
}

/*
** A pair that names no 2 systems, or 1 with a name of 128 bytes, a bad list, or
** a cycle of 2 pairs.
*/
static void break_order(deployed_t *d)
{
    static char past[4 + 128 + 1] = "x:y:";
    const char *const bad[10] = { rules_below(&d->r, 2) ? nullptr : past, "",
        "a", "a:b", "a:b:c:d", ":b:c", "a::c", "a:b:", "a:b:c@1", "a:b:c" };
    const uint32_t k = rules_below(&d->r, 13);
    const uint32_t i = rules_below(&d->r, 2);

    memset(past + 4, 'z', 128);
    d->h.cfg.order = d->pairs;
    d->h.cfg.order_count = 2;
    if (k == 10) {
        d->h.cfg.order = nullptr;
        deployed_say(d, "[order] has 2 pairs Bridge cannot read");
    } else if (k == 12) {
        d->h.cfg.order_count = (1u << 31) + rules_below(&d->r, 9);
        deployed_say(d, "[order] has %u pairs Bridge cannot read",
            d->h.cfg.order_count);
    } else if (k == 11) {
        d->pairs[1] = (bridge_order_t){ d->pairs[0].after,
            d->pairs[0].before };
        deployed_say(d, "[order] contradicts itself: 'a:b:c' would run "
            "before itself");
        deployed_say(d, "[order] contradicts itself: 'a:b:d' would run "
            "before itself");
    } else {
        d->pairs[i].before = bad[k];
        if (k == 9)
            d->pairs[i].after = "a:b:c";
        deployed_say(d, "[order] pair %u does not name two systems", i);
    }
}

static void add_range(deployed_t *d, bridge_range_t g)
{
    bridge_config_t *c = &d->h.cfg;

    c->ranges = d->ranges;
    if (c->range_count == DEPLOYED_RANGES)
        c->range_count--;
    d->ranges[c->range_count++] = g;
}

/* A range of no ids, with the id 0, or 1 id past the last one. */
static void pass_range(deployed_t *d)
{
    const uint32_t most = (uint32_t)d->h.cfg.budget.entities;
    const bridge_range_t bad[5] = { { nullptr, 0, 1 }, { nullptr, 1, 0 },
        { nullptr, 1, most }, { nullptr, most - 1, 2 },
        { nullptr, UINT32_MAX, 2 } };
    const bridge_range_t g = bad[rules_below(&d->r, 5)];

    add_range(d, g);
    deployed_say(d, "[ranges] range %u holds %u ids from %u, and the ids "
        "are 1 to %u", d->h.cfg.range_count - 1, g.count, g.first, most - 1);
}

static void break_range(deployed_t *d)
{
    static char longest[BRIDGE_IDENTITY_MOST + 2] = "a:";
    static const char *const BAD[8] = { "", "a", ":a", "a:", "a:b:c",
        "a:b@1", "::", longest };
    const uint32_t most = (uint32_t)d->h.cfg.budget.entities;
    const bridge_range_t *last;
    const char *name;

    memset(longest + 2, 'l', BRIDGE_IDENTITY_MOST - 1);
    if (rules_below(&d->r, 8) == 0) {
        d->h.cfg.ranges = nullptr;
        d->h.cfg.range_count = 3;
        deployed_say(d, "[ranges] states 3 ranges, and gives no list");
        return;
    }
    if (rules_below(&d->r, 2)) {
        name = BAD[rules_below(&d->r, 8)];
        add_range(d, (bridge_range_t){ name, most - 1, 1 });
        deployed_say(d, "[ranges] range %u names the module '%s', and a "
            "module is named namespace:name", d->h.cfg.range_count - 1,
            name);
        return;
    }
    d->h.cfg.range_count = 1;
    d->h.cfg.ranges = d->ranges;
    last = &d->ranges[0];
    d->ranges[0] = (bridge_range_t){ "a:b", 100, 50 };
    if (rules_below(&d->r, 2)) {
        add_range(d, (bridge_range_t){ "a:b", 1 + 200 * rules_below(&d->r,
            2), 10 });
        deployed_say(d, "[ranges] ranges 0 and 1 both name the module "
            "'a:b'");
        return;
    }
    if (rules_below(&d->r, 2)) {
        add_range(d, (bridge_range_t){ nullptr, last->first + last->count
            - 1, 5 });
        deployed_say(d, "[ranges] ranges 0 and 1 share the id 149");
        return;
    }
    add_range(d, (bridge_range_t){ nullptr, 50, 51 });
    deployed_say(d, "[ranges] ranges 0 and 1 share the id 100");
}

uint32_t deployed_list_faults(const deployed_fault_fn_t **faults)
{
    static const deployed_fault_fn_t FAULTS[] = { break_backend, break_phase,
        break_order, pass_range, break_range };

    *faults = FAULTS;
    return (sizeof(FAULTS) / sizeof(*FAULTS));
}
