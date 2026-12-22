/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

typedef struct {
    uint8_t *image;
    int64_t len;
    bridge_module_usage_row_t rows[8];
    int count;
} kept_t;

static void take_kept(bridge_world_t *w, kept_t *k)
{
    k->image = test_take_whole(w, &k->len);
    k->count = bridge_module_usage(w, k->rows, 8);
}

static void show_kept(const kept_t *was, const kept_t *now)
{
    bool image = was->image && now->image && was->len == now->len
        && !memcmp(was->image, now->image, (size_t)now->len);
    bool usage = was->count > 0 && was->count == now->count
        && !memcmp(was->rows, now->rows, sizeof(was->rows));

    printf("the image unchanged %s, the usage unchanged %s\n", image ? "yes"
        : "no", usage ? "yes" : "no");
}

static void apply_kept(host_t *h, uint8_t *image, int64_t len)
{
    kept_t was = {};
    kept_t now = {};

    if (!strcmp(h->arg, "refused"))
        image[32] ^= 1u;
    take_kept(h->w, &was);
    printf("applied %d\n", bridge_apply_image(h->w, image, (uint64_t)len));
    take_kept(h->w, &now);
    show_kept(&was, &now);
    free(was.image);
    free(now.image);
    host_run_frames(h, 1);
}

void test_keep_image(host_t *h)
{
    bridge_world_t *from;
    int64_t len = 0;
    uint8_t *image;

    test_fill_image(h, 2);
    from = h->w;
    image = test_take_whole(h->w, &len);
    test_fill_image(h, 3);
    if (image)
        apply_kept(h, image, len);
    host_close(h);
    h->w = from;
    free(image);
    host_close(h);
}
