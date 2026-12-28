/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#define INPUTS_OWN
#include "bridge_cut_test.h"
#include "cut.h"
#include "host.h"
#include "rules_run.h"

/*
** Some claims need a thing that only the test build can do, and the program
** `rules` leaves them out: docs/tests/rules.md, *The work*. So each run of the
** test build first shows that it can do each of these things. If 1 of them stops
** working, its claims cannot become silent.
*/
constexpr uint32_t CAN_STEP = 4;
constexpr uint32_t CAN_PUBLISHES = 3;

static bool tell(const char *what, bool can)
{
    if (!can)
        printf("the test build of Bridge does not %s\n", what);
    return (can);
}

static void ignore([[maybe_unused]] void *ud,
    [[maybe_unused]] const bridge_record_t *r)
{
}

static bool refuses(host_t *h)
{
    const bool can = cut_limit(1);
    bridge_world_t *w = bridge_create(&h->cfg, ignore, nullptr);
    const bool refused = cut_refused() != 0;

    (void)cut_limit(0);
    if (w)
        (void)bridge_destroy(w);
    return (can && !w && refused);
}

static bool moves_ticks(bridge_world_t *w)
{
    const bool can = cut_ticks(CAN_STEP);
    const int64_t was = bridge_read_tick(w);
    const bool ran = !bridge_run_phase(w, "update");
    const int64_t now = bridge_read_tick(w);

    return (cut_ticks(1) && can && ran && now >= was + CAN_STEP);
}

bool rules_can_all(void)
{
    const uint32_t taken = cut_taken();
    host_t h;
    bool ok;

    if (!cut_can())
        return (true);
    host_init(&h);
    h.cfg.threads = 2;
    ok = tell("refuse a block past a limit", refuses(&h));
    cut_close(true);
    h.w = bridge_create(&h.cfg, ignore, nullptr);
    cut_close(false);
    ok &= tell("create a world", h.w);
    ok &= tell("count the calls that take memory", cut_taken() != taken);
    ok &= tell("count the bytes of its blocks", cut_heap() > 0);
    ok &= tell("count the bytes of its reservations", cut_held() > 0);
    ok &= tell("count its events and threads", cut_lent() > 0);
    ok &= tell("move the tick by a step", h.w && moves_ticks(h.w));
    ok &= tell("move the publishes by a step", cut_publishes(CAN_PUBLISHES)
        && cut_publishes(1));
    ok &= tell("make a reservation hollow", cut_hollow(true)
        && cut_hollow(false));
    return ((!h.w || !bridge_destroy(h.w)) && ok);
}
