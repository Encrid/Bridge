/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static uint32_t change_word(uint32_t x, uint32_t k)
{
    static const uint32_t FIXED[3] = { 0, 1, UINT32_MAX };

    if (k < 3u)
        return (FIXED[k]);
    if (k == 3u)
        return (x + 1u);
    if (k == 4u)
        return (x - 1u);
    return (x ^ 0x8000'0000u);
}

static void try_word(bridge_world_t *w, const uint8_t **was, uint8_t *copy,
    int64_t *f)
{
    uint32_t x;
    uint32_t to;
    int applied;
    uint64_t now = 0;

    memcpy(&x, was[1] + f[1], 4);
    for (uint32_t k = 0; k < 6u; k++) {
        to = change_word(x, k);
        memcpy(copy + f[1], &to, 4);
        applied = bridge_apply_image(w, copy, (uint64_t)f[0]);
        f[2] += applied == 1;
        f[3] += applied == 0;
        if (!applied && !f[8])
            applied = bridge_apply_image(w, was[0], (uint64_t)f[5]);
        f[4] += applied < 0 || bridge_checksum(w, &now)
            || now != (uint64_t)f[6];
    }
    memcpy(copy + f[1], &x, 4);
}

static void sweep(bridge_world_t *w, uint8_t *base, uint8_t *delta,
    int64_t *f)
{
    const uint8_t *was[2] = { base, delta };
    uint8_t *copy = malloc((size_t)f[0]);

    if (copy)
        memcpy(copy, delta, (size_t)f[0]);
    for (f[1] = f[7]; copy && f[1] + 4 <= f[0]; f[1] += 16)
        try_word(w, was, copy, f);
    host_hush(false);
    printf("swept %lld words of the delta: refused %lld, applied %lld, the "
        "sum kept %s\n", (long long)f[0] / 4, (long long)f[2],
        (long long)f[3], f[4] ? "no" : "yes");
    free(copy);
}

static void say_pages(const uint8_t *delta)
{
    const uint8_t *head = delta + 56;
    uint64_t len;
    uint32_t pages;

    for (uint32_t i = 1; i < 3; i++) {
        memcpy(&len, head + 8, 8);
        head += 16u + ((len + 7u) & ~7ull);
    }
    memcpy(&pages, head + 16u + 8u, 4);
    printf("index pages %u\n", pages);
}

void test_sweep_delta(host_t *h)
{
    uint32_t since = 0;
    bool edge = h->arg[0] == 'e';
    bridge_world_t *server = test_join_drift(h, &since, true,
        edge ? "drift-edge" : "drift-few");
    int64_t f[9] = { [7] = 4 * strtoll(h->arg + edge, nullptr, 10),
        [8] = strchr(h->arg, 'k') != nullptr };
    uint8_t *base = test_take_whole(h->w, &f[5]);
    uint8_t *delta = nullptr;

    (void)bridge_checksum(h->w, (uint64_t *)&f[6]);
    if (server) {
        host_run_frames_unsaid(server, 1);
        delta = test_take_delta(server, since, &f[0]);
    }
    if (delta)
        say_pages(delta);
    host_hush(true);
    if (base && delta)
        sweep(h->w, base, delta, f);
    free(base);
    free(delta);
    host_close(h);
    h->w = server;
    host_close(h);
}

void test_untracked_delta(host_t *h)
{
    bridge_artifact_t a;

    if (host_open(h))
        return;
    test_state_guarded(&a, "drift:drift@0.1.0", "drift");
    a.cfg.spawns = 1600;
    host_load(h, &a);
    host_run_frames_unsaid(h->w, 1);
    printf("delta %lld\n", (long long)bridge_take_delta(h->w, 0,
        (bridge_buffer_t){}));
    host_close(h);
}
