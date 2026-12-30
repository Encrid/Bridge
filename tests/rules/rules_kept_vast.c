/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cut.h"
#include "rules_kept.h"
#include "rules_kept_exact.h"

/*
** A module that states changes near the last size of 32 bits, and an attach that
** is as long as that. The lists of its value name the same bytes, so the value is
** small. It is longer than the room with its head of 24 bytes, so the call is
** refused, and the world stays as it was: docs/extern/bridge.h.md, *The
** reservations*. The test build gives such a queue addresses only.
**
** No world here clones 2^28 entities, whose pairs of ids are 2^32 bytes. It
** needs as many spawns, so 2 GiB of ids that Bridge writes at the load. That
** size goes through the same test of the room, in queue_change.
*/
constexpr uint32_t VAST_LISTS = 512;
constexpr uint32_t VAST_VALUE = VAST_LISTS * sizeof(bridge_text_t);
constexpr uint32_t VAST_MORE = 8'192;
constexpr uint64_t VAST_END = 1ull << 32;

static const char ONE[] = "pa:one@0.1.0";
static const char USED_UP[] = "its changes of %u bytes are used up";

/*
** The header of a worker is written before Bridge compares its arrays with its
** spans. Here the place of the owned ranges is the last 4 bytes of 4 GiB, after
** the private memory. That memory ends at a multiple of the granule of the
** backend, 64 KiB before 4 GiB, so each size of a page keeps these bytes out.
*/
constexpr uint32_t OWNED_TABLES = HOST_TESTS_GRANULE / 4;
constexpr uint32_t OWNED_SETS = 4;
constexpr uint32_t OWNED_AT = sizeof(bridge_query_t) + 4 * OWNED_TABLES + 20;
constexpr uint32_t OWNED_SPANS = OWNED_AT - HOST_TESTS_GRANULE;

static uint32_t get_items(uint64_t total)
{
    return ((uint32_t)((total - VAST_VALUE) / VAST_LISTS) & ~7u);
}

static void state(bridge_module_config_t *cfg, void *ud)
{
    cfg->changes = *(const uint32_t *)ud;
    cfg->scratch = VAST_VALUE + get_items(VAST_END) + VAST_MORE;
}

/* The last list has the bytes that the others leave of the total. */
static void state_lists(uint8_t *value, uint64_t total)
{
    const uint32_t each = get_items(total);
    bridge_text_t text = { VAST_VALUE, each };

    for (uint32_t i = 0; i < VAST_LISTS; i++) {
        if (i + 1u == VAST_LISTS)
            text.len = (uint32_t)(total - VAST_VALUE - (uint64_t)each * i);
        memcpy(value + i * sizeof(text), &text, sizeof(text));
    }
}

static bool try_total(const plan_world_t *w, uint8_t *value, uint32_t room,
    uint64_t total, rules_try_t *t)
{
    const bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH,
        .type = plan_find_type(w->h.w, "pa:Long"), .value = value };
    char want[128];
    bool ok;

    (void)snprintf(want, sizeof(want), USED_UP, room);
    state_lists(value, total);
    plan_forget();
    ok = bridge_write(w->h.w, ONE, &e, 1) && plan_said(want);
    return (ok || kept_fail(t, "a change of %llu bytes, with changes of %u: "
        "%s", (unsigned long long)total, room, plan_heard.error));
}

static bool try_room(uint32_t room, uint8_t *value, rules_try_t *t)
{
    static plan_world_t w;
    const plan_module_t one = { .identity = ONE, .file = "planned-two",
        .state = state, .ud = &room };
    const uint64_t edge = room & ~7u;
    rules_bytes_t b[2] = {};
    plan_t p = {};
    bool ok;

    w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 %u %u 4 pa:Long { bridge_text_t a[%u]; }",
        (uint32_t)BRIDGE_SINGLETON, VAST_VALUE, VAST_LISTS);
    ok = (!plan_open(&w) && !plan_load(&w, &p, &one)) || kept_fail(t,
        "no module with changes of %u: %s", room, plan_heard.error);
    b[0] = ok ? rules_take(w.h.w, -1) : b[0];
    for (uint64_t total = edge - 16; ok && total <= edge + 8; total += 8)
        ok = try_total(&w, value, room, total, t);
    ok = ok && try_total(&w, value, room, VAST_END, t);
    b[1] = ok ? rules_take(w.h.w, -1) : b[1];
    ok = ok && rules_same(b[0], b[1], t, "the world after the refusals");
    free(b[0].at);
    free(b[1].at);
    plan_close(&w);
    return (ok);
}

/*
** An observer of a leave, with an optional type whose record of removed values
** makes the bytes of 1 trigger go past 32 bits. No spans hold it, so the module
** stops at the first leave: docs/extern/bridge_abi.h.md, *Removed values*.
*/
static bool try_removed(uint32_t size, rules_try_t *t)
{
    static plan_world_t w;
    const plan_module_t one = { .identity = ONE, .file = "planned-two" };
    static const uint32_t VALUE = 7;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &VALUE };
    plan_t p = {};
    bool ok;

    w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 %u 4 4 pa:Less { uint32_t v; }",
        (uint32_t)BRIDGE_TABLE);
    plan_add(&p, "t 1 %u %u 1 pa:Most { char a[%u]; }",
        (uint32_t)BRIDGE_TABLE, size, size);
    plan_add(&p, "o %u 0.1.%u,1.1.%u - - -", (uint32_t)BRIDGE_ON_LEAVE,
        (uint32_t)BRIDGE_AND, (uint32_t)BRIDGE_OPTIONAL);
    ok = !plan_open(&w) && !plan_load(&w, &p, &one)
        && !bridge_spawn(w.h.w, ONE, &e.id, 1);
    e.type = ok ? plan_find_type(w.h.w, "pa:Less") : 0;
    ok = ok && !bridge_write(w.h.w, ONE, &e, 1);
    e.kind = BRIDGE_EDIT_DETACH;
    ok = ok && !bridge_write(w.h.w, ONE, &e, 1);
    ok = (ok && plan_said("'oa' no longer fits in its spans")) || kept_fail(t,
        "a leave with an optional type of %u bytes: %s", size,
        plan_heard.error);
    plan_close(&w);
    return (ok);
}

static void state_owned(bridge_module_config_t *cfg, void *)
{
    cfg->spans = OWNED_SPANS;
    cfg->scratch = UINT32_MAX - 3 - OWNED_AT - ((cfg->log_ring + 7) & ~7u)
        - BRIDGE_HEADER_SPLIT;
}

static void set_owned(host_t *h, void *)
{
    h->cfg.budget.sparse_sets = OWNED_SETS;
    h->cfg.budget.tables = OWNED_TABLES - 1 - OWNED_SETS;
    h->cfg.budget.systems = 4;
}

static bool try_owned(rules_try_t *t)
{
    static plan_world_t w;
    const plan_module_t one = { .identity = ONE, .file = "planned",
        .state = state_owned, .split = 2, .spawns = 1 };
    char want[128];
    plan_t p = {};
    bool ok;

    w = (plan_world_t){ .wide = true, .set = set_owned };
    plan_add(&p, "t 1 %u 4 4 pa:N { uint32_t v; }", (uint32_t)BRIDGE_TABLE);
    plan_add(&p, "k update %u 0.%u.%u - -", (uint32_t)BRIDGE_RUN_SPLIT,
        (uint32_t)BRIDGE_READ, (uint32_t)BRIDGE_AND);
    (void)snprintf(want, sizeof(want), "its spans of %u bytes do not hold a "
        "column_base of 0 types by %u tables", OWNED_SPANS, OWNED_TABLES);
    ok = !plan_open(&w);
    plan_forget();
    (void)cut_hollow(true);
    ok = ok && plan_load(&w, &p, &one) && plan_said(want);
    (void)cut_hollow(false);
    plan_close(&w);
    return (ok || kept_fail(t, "a split module with too few spans at the end "
        "of 4 GiB: %s", plan_heard.error));
}

static void set_modules(host_t *h, void *ud)
{
    h->cfg.budget.modules = *(const uint32_t *)ud;
}

/*
** The barrier orders the queues of the modules of the budget and of the workers.
** The sum of these counts passes 32 bits here: docs/intern/storage/
** storage_hold.c.md. Each slice destroys its part of the entities.
*/
static bool try_queues(uint32_t modules, rules_try_t *t)
{
    static plan_world_t w;
    const plan_module_t one = { .identity = ONE, .file = "planned",
        .split = 2, .spawns = 4 };
    static const uint32_t VALUE = 7;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &VALUE };
    uint64_t ids[4];
    plan_t p = {};
    bool ok;

    w = (plan_world_t){ .wide = true, .set = set_modules, .ud = &modules };
    plan_add(&p, "n 3");
    plan_add(&p, "t 1 %u 4 4 pa:N { uint32_t v; }", (uint32_t)BRIDGE_TABLE);
    plan_add(&p, "k update %u 0.%u.%u - 0", (uint32_t)BRIDGE_RUN_SPLIT,
        (uint32_t)BRIDGE_WRITE, (uint32_t)BRIDGE_AND);
    ok = !plan_open(&w) && !plan_load(&w, &p, &one)
        && !bridge_spawn(w.h.w, ONE, ids, 4);
    e.type = ok ? plan_find_type(w.h.w, "pa:N") : 0;
    for (uint32_t i = 0; ok && i < 4; i++) {
        e.id = ids[i];
        ok = !bridge_write(w.h.w, ONE, &e, 1);
    }
    ok = ok && !bridge_run_phase(w.h.w, "update");
    for (uint32_t i = 0; ok && i < 4; i++)
        ok = bridge_read_value(w.h.w, ids[i], e.type, (bridge_buffer_t){})
            == BRIDGE_READ_DEAD;
    plan_close(&w);
    return (ok || kept_fail(t, "2 slices of a world with room for %u modules: "
        "%s", modules, plan_heard.error));
}

bool kept_vast(rules_rng_t *r, rules_try_t *t)
{
    static const uint32_t ROOMS[] = { UINT32_MAX, UINT32_MAX - 7,
        UINT32_MAX - 8, UINT32_MAX - 23, UINT32_MAX - 31, UINT32_MAX - 39 };
    uint8_t *value;
    bool ok;

    if (!cut_limit(0))
        return (true);
    value = calloc(1, VAST_VALUE + get_items(VAST_END) + VAST_MORE);
    ok = value || kept_fail(t, "no memory for a value");
    for (uint32_t i = 0; ok && i < sizeof(ROOMS) / sizeof(*ROOMS); i++)
        ok = try_room(ROOMS[i], value, t);
    for (uint32_t i = 0; ok && i < 3; i++)
        ok = try_removed(UINT32_MAX - 24 + 8 * i, t);
    ok = ok && try_owned(t) && try_queues(UINT32_MAX, t);
    ok = ok && try_room(UINT32_MAX - rules_below(r, 64), value, t);
    free(value);
    return (ok);
}
