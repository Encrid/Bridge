/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "cases.h"

uint8_t *test_take_whole(bridge_world_t *w, int64_t *len)
{
    uint8_t *at;

    *len = bridge_take_image(w, (bridge_buffer_t){ nullptr, 0 });
    at = *len > 0 ? malloc((size_t)*len) : nullptr;
    if (at && bridge_take_image(w, (bridge_buffer_t){ at, (uint64_t)*len })
        != *len)
        *len = -1;
    return (at);
}

void test_take_stopped(host_t *h)
{
    char identity[64];
    bridge_artifact_t a;
    uint64_t sum = 0;
    int64_t len;

    if (host_open(h))
        return;
    test_state_small(&a, identity, "oob");
    a.cfg.on_error = (enum bridge_on_error)strtol(h->arg, nullptr, 10);
    host_load(h, &a);
    len = bridge_take_image(h->w, (bridge_buffer_t){ nullptr, 0 });
    printf("take %s\n", len > 0 ? "sized" : "refused");
    printf("delta %lld\n", (long long)bridge_take_delta(h->w, 0,
        (bridge_buffer_t){}));
    printf("checksum %d\n", bridge_checksum(h->w, &sum));
    printf("apply %d seed %d\n", bridge_apply_image(h->w, &sum, 8),
        bridge_seed_image(h->w, &sum, 8));
    host_close(h);
}
