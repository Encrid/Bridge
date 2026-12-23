/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

static uint32_t change_word(uint32_t x, uint32_t k)
{
    static const uint32_t FIXED[8] = { 0, 1, 2, 3, 4, 8, 16, UINT32_MAX };

    if (k < 8u)
        return (FIXED[k]);
    if (k == 8u)
        return (x + 1u);
    if (k == 9u)
        return (x - 1u);
    if (k == 10u)
        return (x + 8u);
    if (k == 11u)
        return (x - 8u);
    return (x ^ 0x8000'0000u);
}

static void try_word(bridge_world_t *w, const uint8_t *image, uint8_t *copy,
    int64_t *f)
{
    uint32_t x;
    uint32_t to;
    int applied;
    uint64_t now = 0;

    memcpy(&x, image + f[1], 4);
    for (uint32_t k = 0; k < 13u; k++) {
        to = change_word(x, k);
        memcpy(copy + f[1], &to, 4);
        applied = bridge_apply_image(w, copy, (uint64_t)f[0]);
        f[2] += applied == 1;
        f[3] += applied == 0;
        if (!applied && !f[11])
            applied = bridge_apply_image(w, image, (uint64_t)f[0]);
        f[4] += applied < 0 || bridge_checksum(w, &now)
            || now != (uint64_t)f[5];
    }
    f[10]++;
    memcpy(copy + f[1], &x, 4);
}

static void try_seed(bridge_world_t *w, const uint8_t *image, uint8_t *copy,
    int64_t *f)
{
    uint32_t x;
    uint32_t to;
    int seeded;

    memcpy(&x, image + f[1], 4);
    for (uint32_t k = 0; k < 13u; k++) {
        to = change_word(x, k);
        memcpy(copy + f[1], &to, 4);
        seeded = bridge_seed_image(w, copy, (uint64_t)f[0]);
        f[6] += seeded == 1;
        f[7] += seeded == 0;
    }
    memcpy(copy + f[1], &x, 4);
}

static void sweep_seeds(host_t *h, uint8_t *image, int64_t *f)
{
    bridge_world_t *w = bridge_create(&h->cfg, h->sink, h->ud);

    for (f[1] = f[8]; w && f[1] + 4 <= f[0]; f[1] += f[9])
        try_seed(w, image, image + f[0], f);
    host_hush(false);
    printf("swept %lld words: refused %lld, applied %lld, the sum kept %s\n",
        (long long)f[10], (long long)f[2], (long long)f[3],
        f[4] ? "no" : "yes");
    printf("swept the seed: refused %lld, seeded %lld, the whole seeded %s\n",
        (long long)f[6], (long long)f[7], w && !bridge_seed_image(w, image,
        (uint64_t)f[0]) ? "yes" : "no");
    (void)bridge_destroy(w);
}

/*
** how is "from/step": each word from the word from, step words apart. With
** "from/step/left", the sweep leaves each spoiled image that applied in the
** world, so the sum of the world is not kept.
*/
void host_sweep_image(host_t *h, const char *how)
{
    bridge_world_t *w = h->w;
    int64_t len = w ? bridge_take_image(w, (bridge_buffer_t){}) : -1;
    uint8_t *image = len > 0 ? malloc(2 * (size_t)len) : nullptr;
    uint64_t sum = 0;
    const char *slash = strchr(how, '/');
    int64_t f[12] = { len, [8] = slash ? 4 * strtoll(how, nullptr, 10) : 0,
        [9] = slash ? 4 * strtoll(slash + 1, nullptr, 10) : 4,
        [11] = slash && strchr(slash + 1, '/') };

    if (!image || bridge_take_image(w, (bridge_buffer_t){ image,
        (uint64_t)len }) != len || bridge_checksum(w, &sum)) {
        free(image);
        return;
    }
    memcpy(image + len, image, (size_t)len);
    f[5] = (int64_t)sum;
    host_hush(true);
    for (f[1] = f[8]; f[1] + 4 <= len; f[1] += f[9])
        try_word(w, image, image + len, f);
    sweep_seeds(h, image, f);
    free(image);
}
