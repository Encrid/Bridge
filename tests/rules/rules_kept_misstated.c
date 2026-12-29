/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_kept_exact.h"
#include "rules_spoiled.h"

/*
** An image that names an id 2 times in a worker of a split module, and a delta
** that leaves out the value of a new row.
*/
constexpr uint32_t MISSTATED_ROWS = 64;
constexpr uint32_t MISSTATED_ROWS_AT = 4;
constexpr uint32_t MISSTATED_IDS = 8;

static const char ONE[] = "pa:one@0.1.0";

/* The last module of the section is a worker. It holds its first id 2 times. */
static bool name_twice(rules_bytes_t b)
{
    uint64_t len;
    uint32_t *at = spoil_body(b, SPOIL_CHANGES, &len);
    const uint32_t *end = at + len / 4u;
    uint32_t *next = at;

    while (next < end) {
        at = next;
        next += MISSTATED_IDS + 2ull * at[6] + 2u;
    }
    if (next != end || at[6] < 2)
        return (false);
    memcpy(at + MISSTATED_IDS + 2, at + MISSTATED_IDS, 8);
    return (true);
}

/* A world that took the image takes the good one, so each id goes back 1 time. */
static bool try_worker(rules_try_t *t)
{
    static plan_world_t w;
    const plan_module_t one = { .identity = ONE, .file = "planned",
        .split = 2, .spawns = 4 };
    rules_bytes_t bad = {};
    rules_bytes_t good = {};
    plan_t p = {};
    bool ok;

    w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 1 4 4 pa:N { uint32_t v; }");
    plan_add(&p, "k update %u 0.1.%u - 0", BRIDGE_RUN_SPLIT,
        (uint32_t)BRIDGE_AND);
    ok = !plan_open(&w) && !plan_load(&w, &p, &one)
        && !bridge_run_phase(w.h.w, "update");
    bad = ok ? rules_take(w.h.w, -1) : bad;
    good = ok ? rules_take(w.h.w, -1) : good;
    ok = (ok && name_twice(bad)) || kept_fail(t, "no worker with 2 ids: %s",
        plan_heard.error);
    plan_forget();
    ok = ok && ((bridge_apply_image(w.h.w, bad.at, (uint64_t)bad.len)
        && plan_said("a spawn block or a clone holds an id"))
        || kept_fail(t, "a worker holds an id 2 times: %s",
        plan_heard.error));
    if (!ok && good.at)
        (void)bridge_apply_image(w.h.w, good.at, (uint64_t)good.len);
    free(good.at);
    free(bad.at);
    plan_close(&w);
    return (ok);
}

/* A toggle on so many entities, each with a value that is odd. */
static bool give_odd(bridge_world_t *w, uint32_t type)
{
    static bridge_edit_t e[MISSTATED_ROWS];
    static const uint32_t odd = 0x01010101u;
    uint64_t ids[MISSTATED_ROWS];
    const bool ok = !bridge_spawn(w, ONE, ids, MISSTATED_ROWS);

    for (uint32_t i = 0; i < MISSTATED_ROWS; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, type, ids[i], &odd };
    return (ok && !bridge_write(w, ONE, e, MISSTATED_ROWS)
        && !bridge_run_phase(w, "update"));
}

/* 1 entity more, whose toggle is off and whose value is 0. */
static bool give_off(bridge_world_t *w, uint32_t type)
{
    static const uint8_t off = 0;
    uint64_t id;
    const bool ok = !bridge_spawn(w, ONE, &id, 1);
    const bridge_edit_t e[2] = {
        { BRIDGE_EDIT_ATTACH, type, id, nullptr },
        { BRIDGE_EDIT_TOGGLE, type, id, &off }
    };

    return (ok && !bridge_write(w, ONE, e, 2)
        && !bridge_run_phase(w, "update"));
}

/* The delta has 1 table with 1 new row, and the column of it goes. */
static bool leave_out(rules_bytes_t *b)
{
    uint64_t len;
    uint32_t *at = spoil_body(*b, MISSTATED_ROWS_AT, &len);

    if (len != 80 || at[8] != MISSTATED_ROWS || at[13] != 1)
        return (false);
    at[13] = 0;
    spoil_end(b, at, len, 14);
    return (true);
}

/*
** A row that the image of the delta does not have is off and 0, if the delta
** states nothing of it. So this delta gives the world that it states.
*/
static bool try_row(rules_try_t *t)
{
    static plan_world_t w[2];
    rules_bytes_t b = {};
    plan_t p = {};
    uint32_t type;
    int64_t since;
    bool ok = true;

    plan_add(&p, "t 1 %u 4 4 pa:On { uint32_t v; }", (uint32_t)BRIDGE_TOGGLE);
    for (uint32_t i = 0; ok && i < 2; i++) {
        w[i] = (plan_world_t){ .wide = true };
        ok = plan_open_one(&w[i], i, &p, nullptr, 0);
    }
    type = ok ? plan_find_type(w[0].h.w, "pa:On") : 0;
    ok = ok && give_odd(w[0].h.w, type) && kept_carry(&w[0], &w[1], -1, t);
    since = ok ? bridge_read_tick(w[0].h.w) : 0;
    ok = ok && give_off(w[0].h.w, type);
    b = ok ? rules_take(w[0].h.w, since) : b;
    ok = (ok && leave_out(&b)) || kept_fail(t, "no delta of 1 row: %s",
        plan_heard.error);
    ok = ok && (!bridge_apply_image(w[1].h.w, b.at, (uint64_t)b.len)
        || kept_fail(t, "a delta without a row of zeros: %s",
        plan_heard.error));
    free(b.at);
    for (uint32_t i = 0; i < 2; i++)
        plan_close(&w[i]);
    return (ok);
}

bool kept_misstated(rules_try_t *t)
{
    return (try_worker(t) && try_row(t));
}
