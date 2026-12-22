/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static uint8_t *find_section(uint8_t *at, uint32_t k)
{
    uint8_t *head = at + 40;
    uint64_t len;

    for (uint32_t i = 1; i < k; i++) {
        memcpy(&len, head + 8, 8);
        head += 16u + ((len + 7u) & ~7ull);
    }
    return (head);
}

static void add_u64(uint8_t *at, uint64_t by)
{
    uint64_t v;

    memcpy(&v, at, 8);
    v += by;
    memcpy(at, &v, 8);
}

static int64_t spoil(const host_t *h, uint8_t *at, int64_t len)
{
    test_spoil_names(h->arg, at);
    if (!strcmp(h->arg, "truncated"))
        return (len - 8);
    if (!strcmp(h->arg, "short"))
        return (12);
    if (!strcmp(h->arg, "past"))
        add_u64(find_section(at, 11) + 8, 4096);
    if (!strcmp(h->arg, "overlap"))
        add_u64(find_section(at, 1) + 8, 8);
    if (!strcmp(h->arg, "count"))
        memset(find_section(at, 3) + 16, 0xff, 4);
    if (!strcmp(h->arg, "shape"))
        at[32] ^= 1u;
    if (!strcmp(h->arg, "order"))
        find_section(at, 2)[0] = 3;
    return (len);
}

static void apply_to(host_t *h, uint8_t *image, int64_t len, uint64_t sum)
{
    uint64_t was = 0;
    uint64_t got = 0;

    (void)bridge_checksum(h->w, &was);
    len = spoil(h, image, len);
    printf("applied %d\n", bridge_apply_image(h->w, image, (uint64_t)len));
    (void)bridge_checksum(h->w, &got);
    printf("sum of the image %s, unchanged %s\n", got == sum ? "yes" : "no",
        got == was ? "yes" : "no");
    host_run_frames(h, 1);
}

void test_apply_image(host_t *h)
{
    bridge_world_t *from;
    int64_t len = 0;
    uint8_t *image;
    uint64_t sum = 0;

    test_fill_image(h, 2);
    from = h->w;
    image = test_take_whole(h->w, &len);
    (void)bridge_checksum(h->w, &sum);
    test_fill_image(h, 3);
    if (image)
        apply_to(h, image, len, sum);
    host_close(h);
    h->w = from;
    free(image);
    host_close(h);
}
