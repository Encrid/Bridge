/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static void flip_one(host_t *h, const uint8_t *image, uint8_t *copy,
    int64_t *f)
{
    int64_t len = f[0];
    int applied;

    memcpy(copy, image, (size_t)len);
    copy[f[3]] ^= 0xffu;
    copy[32] ^= (uint8_t)!strcmp(h->arg, "shape");
    applied = bridge_apply_image(h->w, copy, (uint64_t)len);
    f[1] += applied == 1;
    f[2] += applied == 0;
    if (applied)
        return;
    host_run_frames_unsaid(h->w, 1);
    if (bridge_apply_image(h->w, image, (uint64_t)len)) {
        host_close(h);
        test_fill_image(h, 0);
    }
}

static void hush([[maybe_unused]] void *ud,
    [[maybe_unused]] const bridge_record_t *r)
{
}

void test_set_quiet(host_t *h)
{
    h->cfg.backend_count = 1;
    h->sink = hush;
}

void test_flip_image(host_t *h)
{
    int64_t len = 0;
    uint8_t *image;
    uint8_t *copy;
    int64_t f[4] = {};

    h->cfg.validate = BRIDGE_TRUE;
    test_fill_image(h, 0);
    image = test_take_whole(h->w, &len);
    copy = image ? malloc((size_t)len) : nullptr;
    f[0] = copy ? len : 0;
    for (f[3] = 0; f[3] < f[0]; f[3]++)
        flip_one(h, image, copy, f);
    printf("flips %s, each refused or applied %s\n", f[0] > 0 ? "yes"
        : "no", f[1] + f[2] == f[0] ? "yes" : "no");
    printf("applied %lld of %lld\n", (long long)f[2], (long long)f[0]);
    free(copy);
    free(image);
    host_close(h);
}
