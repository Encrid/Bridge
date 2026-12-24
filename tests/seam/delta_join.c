/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static const char DRIFT[] = "drift:drift@0.1.0";

constexpr uint32_t JOIN_SEEDS = 8;

enum join_kind { JOIN_BAG, JOIN_SHAKE, JOIN_SHORT, JOIN_KINDS };

static const char *const JOINS[JOIN_KINDS] = { "bag", "shake",
    "spawn-short" };

static void hush(void *ud, const bridge_record_t *r)
{
    (void)ud;
    (void)r;
}

static bool give_bag(host_t *k, bridge_world_t *server, uint32_t seed)
{
    alignas(8) uint8_t v[24] = {};
    const uint32_t head[2] = { 16, 2 };
    const int32_t items[2] = { 4, (int32_t)(5u + seed % 4u) };
    uint32_t type = test_find_type(k, "drift:Bag");
    bridge_edit_t off = { BRIDGE_EDIT_DETACH, type, 0, nullptr };
    bridge_edit_t on = { BRIDGE_EDIT_ATTACH, type, 0, v };

    memcpy(v, head, sizeof(head));
    memcpy(v + 16, items, sizeof(items));
    return (!bridge_write(server, DRIFT, &off, 1)
        && !bridge_write(server, DRIFT, &on, 1));
}

static const char *spawn_short(host_t *k, bridge_world_t *server,
    uint32_t seed, uint32_t *since)
{
    uint64_t ids[2000] = {};
    int64_t len = 0;
    uint8_t *whole;
    const char *wrong = nullptr;

    if (bridge_spawn(server, DRIFT, ids, 1u + seed % 5u)
        || bridge_spawn(server, DRIFT, ids, 2000) != 1)
        return ("the spawn of 2000 ids did not refill short");
    whole = test_take_whole(server, &len);
    *since = (uint32_t)bridge_read_tick(server);
    if (!whole || bridge_apply_image(k->w, whole, (uint64_t)len))
        wrong = "the client does not join after the short refill";
    free(whole);
    return (wrong);
}

static const char *joined(host_t *k, bridge_world_t *server, uint32_t since,
    bool skip)
{
    int64_t len = 0;
    uint8_t *delta = test_take_delta(server, since, &len);
    uint64_t sum[2] = { 0, 1 };
    const char *wrong = nullptr;

    if (!delta)
        return ("no delta");
    if (!skip && bridge_apply_image(k->w, delta, (uint64_t)len))
        wrong = "the delta is refused";
    (void)bridge_checksum(server, &sum[0]);
    (void)bridge_checksum(k->w, &sum[1]);
    if (!wrong && sum[0] != sum[1])
        wrong = "the client does not have the sum of the server";
    if (!wrong && !test_same_image(server, k->w))
        wrong = "the client does not have the image of the server";
    free(delta);
    return (wrong);
}

static const char *join_kind(host_t *h, uint32_t kind, uint32_t seed,
    bool skip)
{
    host_t k;
    uint32_t since = 0;
    bridge_world_t *server;
    const char *wrong = "no server world";

    host_init(&k, 0, nullptr);
    k.kept = h->kept;
    k.arg = JOINS[kind];
    test_set_shown(&k);
    k.sink = hush;
    server = test_join_drift(&k, &since, kind != JOIN_SHORT, nullptr);
    if (server && kind == JOIN_SHORT)
        wrong = spawn_short(&k, server, seed, &since);
    else if (server && kind == JOIN_BAG && !give_bag(&k, server, seed))
        wrong = "the bag is not given again";
    else if (server)
        wrong = nullptr;
    if (server && !wrong) {
        host_run_frames_unsaid(server, kind == JOIN_SHAKE
            ? 1 + (int)(seed % 3u) : 1);
        wrong = joined(&k, server, since, skip);
    }
    if (k.w)
        (void)bridge_destroy(k.w);
    if (server)
        (void)bridge_destroy(server);
    return (wrong);
}

/*
** A client that applies the delta of a server since its join has the sum and
** the image of the server. Each seed gives a singleton list again with items
** of its own, stirs the lists for frames of its own, and spawns ids of its
** own before a spawn of 2000 ids, which must refill the block short: the
** first spawn gives 0 and the second 1. A seed counts as reached only when
** it passes. The false variant takes the delta and does not apply it.
*/
void test_delta_join(host_t *h)
{
    bool skip = h->arg && !strcmp(h->arg, "skip");
    uint32_t reached[JOIN_KINDS] = {};
    uint32_t failed = 0;
    const char *wrong;

    for (uint32_t seed = 1; seed <= JOIN_SEEDS; seed++)
        for (uint32_t kind = 0; kind < JOIN_KINDS; kind++) {
            wrong = join_kind(h, kind, seed, skip);
            reached[kind] += !wrong;
            failed += wrong != nullptr;
            if (wrong)
                printf("join: seed %u: FAIL: %s, in %s\n", seed, wrong,
                    JOINS[kind]);
        }
    for (uint32_t kind = 0; kind < JOIN_KINDS; kind++)
        printf("join: reached %s %u\n", JOINS[kind], reached[kind]);
    printf("join: seeds 1 to %u: %u kinds, %u failed\n", JOIN_SEEDS,
        JOIN_KINDS, failed);
}
