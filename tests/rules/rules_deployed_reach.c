/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_deployed.h"

constexpr uint64_t REACH = UINT64_C(1) << 32;
constexpr int64_t NO_ADDRESSES = INT64_C(1) << 62;

/*
** The bytes that a refusal of the shared memory states after its text, or 0.
** The backend asks for more addresses than a system has. So the system refuses
** each memory that is short enough, and no memory is taken: the other programs
** of the machine keep theirs.
*/
static uint64_t ask_len(uint64_t columns, const char *text)
{
    bridge_setting_t shape[4];
    unsigned long long len = 0;
    const char *at;
    bridge_world_t *w;
    host_t h;

    host_init(&h);
    memcpy(shape, h.backends[0].settings, sizeof(shape));
    shape[1].v.i = NO_ADDRESSES;
    h.backends[0].settings = shape;
    h.cfg.budget.columns = columns;
    plan_forget();
    w = bridge_create(&h.cfg, plan_hear, nullptr);
    if (w)
        (void)bridge_destroy(w);
    at = strstr(plan_heard.error, text);
    if (at)
        (void)sscanf(at + strlen(text), "%llu", &len);
    return (len);
}

/*
** The heap ends at a multiple of 16, and the columns start there. So the most
** columns of a shared memory of 4 GiB are a multiple of 16 too: the memory has
** no byte after them. The ends are `from`, which fits, and 1 granule more.
*/
static bool fill_reach(uint64_t from, const char *gives, rules_try_t *t)
{
    uint64_t past = from + HOST_TESTS_GRANULE;
    uint64_t half;

    while (past - from > 1) {
        half = from + (past - from) / 2;
        if (ask_len(half, gives) == REACH)
            from = half;
        else
            past = half;
    }
    return (from % 16 == 0 || kept_fail(t, "a shared memory of 4 GiB has at "
        "most %llu bytes of columns", (unsigned long long)from));
}

/*
** An offset of 32 bits reaches a shared memory of 4 GiB, and none that is
** longer: docs/extern/bridge.h.md, *bridge_budget_t*. The most columns are too
** long by the parts before them, rounded up to whole granules. Without that
** excess, the memory is 4 GiB: then only the system refuses it. 1 granule more
** is too long.
*/
bool deployed_reach(rules_try_t *t)
{
    static const char LONG[] = "[budget] cannot be satisfied: the shared "
        "memory would be ";
    static const char GIVES[] = "[budget] cannot be satisfied: the operating "
        "system would not give ";
    const uint64_t most = ask_len(UINT32_MAX, LONG);
    const uint64_t over = most - REACH;
    uint64_t columns = REACH - over + HOST_TESTS_GRANULE;

    if (most <= REACH || over >= REACH)
        return (kept_fail(t, "columns of 4294967295 bytes: %s",
            plan_heard.error));
    if (ask_len(REACH - over, GIVES) != REACH)
        return (kept_fail(t, "a shared memory of 4 GiB is refused: %s",
            plan_heard.error));
    columns = columns < REACH ? columns : UINT32_MAX;
    if (!fill_reach(REACH - over, GIVES, t))
        return (false);
    return (ask_len(columns, LONG) == REACH + HOST_TESTS_GRANULE
        || kept_fail(t, "a shared memory of 4 GiB and 1 granule says %s",
            plan_heard.error));
}
