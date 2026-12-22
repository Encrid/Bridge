/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

static uint8_t *base;
static int64_t base_len;
static uint32_t since;
static int64_t counts[3];

static uint8_t *take(bridge_world_t *w, int64_t *len, bool delta)
{
    bridge_buffer_t out = {};
    uint8_t *at;

    *len = delta ? bridge_take_delta(w, since, out) : bridge_take_image(w,
        out);
    at = *len > 0 ? malloc((size_t)*len) : nullptr;
    out = (bridge_buffer_t){ at, (uint64_t)*len };
    if (at && delta)
        (void)bridge_take_delta(w, since, out);
    else if (at)
        (void)bridge_take_image(w, out);
    return (at);
}

void host_delta_before(host_t *h)
{
    free(base);
    base = nullptr;
    if (!getenv("HOST_DELTA"))
        return;
    since = (uint32_t)bridge_read_tick(h->w);
    base = take(h->w, &base_len, false);
}

void host_delta_after(host_t *h)
{
    int64_t len = 0;
    uint8_t *delta = base ? take(h->w, &len, true) : nullptr;
    uint64_t sum[2] = { 0, 1 };
    bool whole = false;

    if (!delta)
        return;
    whole = strcmp(getenv("HOST_DELTA"), "base") != 0;
    (void)bridge_checksum(h->w, &sum[0]);
    counts[0]++;
    if (!bridge_apply_image(h->w, base, (uint64_t)base_len)
        && (!whole || !bridge_apply_image(h->w, delta, (uint64_t)len)))
        counts[1]++;
    (void)bridge_checksum(h->w, &sum[1]);
    counts[2] += sum[0] != sum[1];
    free(delta);
}

void host_delta_say(void)
{
    free(base);
    base = nullptr;
    if (getenv("HOST_DELTA"))
        printf("deltas %lld: applied %lld, refused %lld, the sum kept %s\n",
            (long long)counts[0], (long long)counts[1],
            (long long)(counts[0] - counts[1]), counts[2] ? "no" : "yes");
    for (int i = 0; i < 3; i++)
        counts[i] = 0;
}
