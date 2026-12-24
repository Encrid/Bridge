/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static const char FIRST[] = "join:first@0.1.0";
static const char SECOND[] = "join:second@0.1.0";

void test_set_join(host_t *h)
{
    h->cfg.backend_count = 1;
    h->cfg.budget.sparse_sets = 1;
    h->sink = host_print_record;
}

static void load_as(host_t *h, const char *identity, const char *file,
    bool again)
{
    bridge_artifact_t a;

    host_state_guarded(&a, identity, file);
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    a.cfg.spawns = 4;
    if (again)
        host_reload(h, &a);
    else
        host_load(h, &a);
}

static void serve(host_t *h)
{
    static const uint32_t by = 7;
    uint64_t id = 0;
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, 0, 0, &by };

    if (host_open(h))
        return;
    load_as(h, FIRST, "join", false);
    load_as(h, SECOND, "join-second", false);
    load_as(h, FIRST, "join-more", true);
    (void)bridge_spawn(h->w, FIRST, &id, 1);
    e.id = id;
    e.type = test_find_type(h, "join:C");
    (void)bridge_write(h->w, FIRST, &e, 1);
    host_run_frames(h, 1);
}

static void join(host_t *h, const uint8_t *image, int64_t len)
{
    bool other = !strcmp(h->arg, "other");
    bool late = !strcmp(h->arg, "late");

    if (host_open(h))
        return;
    if (late)
        load_as(h, FIRST, "join-more", false);
    if (strcmp(h->arg, "own"))
        printf("seeded %d\n", bridge_seed_image(h->w, image,
            (uint64_t)len));
    if (!strcmp(h->arg, "seed"))
        printf("a cut image %d\n", bridge_seed_image(h->w, image, 40));
    if (!late)
        load_as(h, FIRST, other ? "join" : "join-more", false);
    load_as(h, SECOND, other ? "join-other" : "join-second", false);
    printf("applied %d\n", bridge_apply_image(h->w, image, (uint64_t)len));
}

void test_join_image(host_t *h)
{
    bridge_world_t *server;
    int64_t len = 0;
    uint8_t *image;
    uint64_t sum = 0;
    uint64_t got = 0;

    serve(h);
    server = h->w;
    image = test_take_whole(h->w, &len);
    (void)bridge_checksum(h->w, &sum);
    if (image)
        join(h, image, len);
    (void)bridge_checksum(h->w, &got);
    printf("same sum %s\n", sum == got ? "yes" : "no");
    host_close(h);
    h->w = server;
    free(image);
    host_close(h);
}
