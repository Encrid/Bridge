/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_deployed.h"

constexpr uint64_t REACH = UINT64_C(1) << 32;

/* The bytes that a refusal of the shared memory states, or 0 with none. */
static uint64_t ask_len(uint64_t columns)
{
    static const char TEXT[] = "[budget] cannot be satisfied: the shared "
        "memory would be ";
    unsigned long long len = 0;
    const char *at;
    bridge_world_t *w;
    host_t h;

    host_init(&h);
    h.cfg.budget.columns = columns;
    plan_forget();
    w = bridge_create(&h.cfg, plan_hear, nullptr);
    if (w)
        (void)bridge_destroy(w);
    at = strstr(plan_heard.error, TEXT);
    if (at)
        (void)sscanf(at + sizeof(TEXT) - 1, "%llu", &len);
    return (len);
}

/*
** An offset of 32 bits reaches a shared memory of 4 GiB, and none that is
** longer: docs/extern/bridge.h.md, *bridge_budget_t*. The most columns are too
** long by the parts before them, rounded up to whole granules. Without that
** excess, the memory is 4 GiB: then only the system can refuse it. No page of
** that world is written. 1 granule more is too long.
*/
bool deployed_reach(rules_try_t *t)
{
    const uint64_t most = ask_len(UINT32_MAX);
    const uint64_t over = most - REACH;
    uint64_t columns = REACH - over + HOST_TESTS_GRANULE;
    uint64_t len;

    if (most <= REACH || over >= REACH)
        return (kept_fail(t, "columns of 4294967295 bytes: %s",
            plan_heard.error));
    if (ask_len(REACH - over))
        return (kept_fail(t, "a shared memory of 4 GiB is refused: %s",
            plan_heard.error));
    columns = columns < REACH ? columns : UINT32_MAX;
    len = ask_len(columns);
    return (len == REACH + HOST_TESTS_GRANULE || kept_fail(t, "a shared "
        "memory of 4 GiB and 1 granule says %s", plan_heard.error));
}
