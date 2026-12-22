/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static bool is_same(bridge_world_t *a, bridge_world_t *b)
{
    uint64_t one = 0;
    uint64_t two = 1;

    return (!bridge_checksum(a, &one) && !bridge_checksum(b, &two)
        && one == two);
}

static void step_both(bridge_world_t *server, bridge_world_t *client)
{
    int same = 0;

    for (int i = 0; i < 4; i++) {
        host_run_frames_unsaid(server, 1);
        host_run_frames_unsaid(client, 1);
        same += is_same(server, client);
    }
    printf("same sum after each of 4 frames %s\n", same == 4 ? "yes" : "no");
}

void test_step_image(host_t *h)
{
    bridge_world_t *server;
    int64_t len = 0;
    uint8_t *image;

    test_fill_image(h, 2);
    server = h->w;
    host_run_frames(h, strcmp(h->arg, "before") != 0);
    image = test_take_whole(h->w, &len);
    host_run_frames(h, !strcmp(h->arg, "before"));
    test_fill_image(h, -1);
    if (image)
        printf("applied %d\n", bridge_apply_image(h->w, image,
            (uint64_t)len));
    printf("same sum now %s\n", is_same(server, h->w) ? "yes" : "no");
    step_both(server, h->w);
    host_close(h);
    h->w = server;
    free(image);
    host_close(h);
}
