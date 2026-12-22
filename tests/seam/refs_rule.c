/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

/*
** The rule of the kept entries. Each seed makes random edits of ref fields
** on a pool of holders, then runs a barrier. After each barrier, the entries
** of each live holder must be the entries that a full rebuild would make: one
** for each type and target that its fields of clear or cascade name, and no
** field names a dead entity. The barrier keeps the entries of a holder whose fields match them
** (storage_refs_same), so a fault there gives a missing or stale entry.
*/

static const char DRIFT[] = "drift:drift@0.1.0";

enum { POOL = 24, STEPS = 12, SEEDS = 200 };

typedef struct {
    uint64_t pool[POOL];
    uint32_t type[4];
    uint64_t seed;
    const uint8_t *refs;
    uint32_t high;
} rule_t;

static uint32_t roll(rule_t *u, uint32_t n)
{
    u->seed ^= u->seed << 13;
    u->seed ^= u->seed >> 7;
    u->seed ^= u->seed << 17;
    return ((uint32_t)(u->seed >> 11) % n);
}

static void edit(bridge_world_t *w, rule_t *u)
{
    uint64_t v[2] = { u->pool[roll(u, POOL)], u->pool[roll(u, POOL)] };
    uint32_t k = roll(u, 6);
    uint32_t at = roll(u, POOL);
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, u->type[k < 3 ? k : 0],
        u->pool[at], v };

    if (k == 3) {
        e.kind = BRIDGE_EDIT_DETACH;
        e.type = u->type[roll(u, 2)];
        e.value = nullptr;
    }
    if (k == 4) {
        e.kind = BRIDGE_EDIT_DESTROY;
        e.type = 0;
        e.value = nullptr;
    }
    if (k == 5 && !bridge_spawn(w, DRIFT, &u->pool[at], 1)) {
        e.type = u->type[3];
        e.id = u->pool[at];
    }
    (void)bridge_write(w, DRIFT, &e, 1);
}

/*
** Gives 0 when the entries of a live holder match its fields, else the
** reason. f holds Link, then the 2 fields of Tie. A type has one entry for
** each target that its fields name, so 2 fields of Tie with one target give
** one entry.
*/
static const char *check_holder(bridge_world_t *w, rule_t *u, uint64_t id)
{
    uint64_t f[3] = {};
    int32_t pos = 0;
    uint32_t rh;
    uint32_t e;
    uint32_t n[2] = {};
    uint64_t g[4] = {};

    if (bridge_read_value(w, id, u->type[3], (bridge_buffer_t){ &pos, 4 })
        == BRIDGE_READ_DEAD)
        return (nullptr);
    (void)bridge_read_value(w, id, u->type[0], (bridge_buffer_t){ f, 8 });
    (void)bridge_read_value(w, id, u->type[1], (bridge_buffer_t){ f + 1,
        16 });
    memcpy(&rh, u->refs, 4);
    for (int i = 0; i < 3; i++) {
        if (f[i] && bridge_read_value(w, f[i], u->type[3], (bridge_buffer_t){
            &pos, 4 }) == BRIDGE_READ_DEAD)
            return ("a field names a dead entity");
    }
    n[0] = (f[0] != 0) + (f[1] != 0) + (f[2] != 0 && f[2] != f[1]);
    memcpy(&e, u->refs + 16 + 32ull * (rh - 1u) + 4ull * u->high
        + 4ull * (uint32_t)id, 4);
    while (e && n[1] < 4) {
        memcpy(&g[n[1]], u->refs + 16 + 32ull * (e - 1u), 8);
        n[1]++;
        memcpy(&e, u->refs + 16 + 32ull * (e - 1u) + 24, 4);
    }
    for (int i = 0; i < 3; i++) {
        if (f[i] && (f[i] == f[0]) + (f[i] == f[1] || f[i] == f[2])
            != (f[i] == g[0]) + (f[i] == g[1]) + (f[i] == g[2])
            + (f[i] == g[3]))
            return ("a field has no entry, or a second one");
    }
    return (n[0] == n[1] ? nullptr : "the entries are not one for each field");
}

static int check(host_t *h, rule_t *u, uint32_t seed, uint32_t step)
{
    int64_t len = 0;
    uint8_t *at = test_take_whole(h->w, &len);
    int64_t size = test_section_len(at, len, 40, 7);
    const uint8_t *p = at + 40;
    uint64_t n;
    uint32_t rh = 0;
    const char *why = at ? nullptr : "no image";

    for (uint32_t i = 1; at && i < 7; i++) {
        memcpy(&n, p + 8, 8);
        p += 16u + ((n + 7u) & ~7ull);
    }
    u->refs = p + 16;
    if (at)
        memcpy(&rh, u->refs, 4);
    u->high = at ? (uint32_t)((size - 16 - 32ll * (rh - 1u)) / 8) : 0;
    for (int i = 0; !why && i < POOL; i++)
        why = check_holder(h->w, u, u->pool[i]);
    if (why)
        printf("seed %u step %u: %s\n", seed, step, why);
    free(at);
    return (why != nullptr);
}

static int run_seed(host_t *h, uint32_t seed)
{
    static const char *names[4] = { "drift:Link", "drift:Tie", "drift:Keep",
        "drift:Pos" };
    bridge_artifact_t a;
    rule_t u = { .seed = 0x9E37'79B9'7F4A'7C15ull * seed };
    bridge_table_row_t t;
    int failed = 0;

    h->cfg.budget.references = 1024;
    if (host_open(h))
        return (1);
    test_state_guarded(&a, DRIFT, "drift-refs");
    a.cfg.spawns = 1600;
    host_load(h, &a);
    host_run_frames_unsaid(h->w, 1);
    for (int i = 0; i < 4; i++)
        u.type[i] = test_find_type(h, names[i]);
    t = test_find_table(h->w, u.type[0], 0);
    for (uint32_t i = 0; t.ids && i < POOL; i++)
        u.pool[i] = t.ids[i * (t.rows / POOL)];
    for (uint32_t s = 0; t.ids && !failed && s < STEPS; s++) {
        for (uint32_t k = roll(&u, 4); k < 4; k++)
            edit(h->w, &u);
        host_run_frames_unsaid(h->w, 1);
        failed = check(h, &u, seed, s);
    }
    host_close(h);
    return (failed || !t.ids);
}

void test_refs_rule(host_t *h)
{
    int failed = 0;

    for (uint32_t seed = 1; seed <= SEEDS; seed++)
        failed += run_seed(h, seed);
    printf("seeds %d, failed %d\n", SEEDS, failed);
}
