/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static void state_swapper(bridge_artifact_t *a, const char *identity,
    const char *file)
{
    test_state_guarded(a, identity, file);
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
}

void test_read_singleton(host_t *h)
{
    bridge_artifact_t a;
    int32_t v[2] = { 99, 99 };
    int n;

    if (host_open(h))
        return;
    state_swapper(&a, "game:swapper@0.1.0", "swapper");
    host_load(h, &a);
    if (!strcmp(h->arg, "set")) {
        state_swapper(&a, "game:swapper@0.2.0", "swapper-second");
        host_reload(h, &a);
    }
    host_run_frames(h, 1);
    n = bridge_read_value(h->w, 0, test_find_type(h, "game:S"),
        (bridge_buffer_t){ v, sizeof(v) });
    printf("game:S %d %d\n", n, v[0]);
    host_close(h);
}

void test_read_post_value(host_t *h)
{
    static const char post[] = "post:post@0.1.0";
    uint32_t value[2] = { 5, 99 };
    bridge_artifact_t a;
    uint64_t id = 0;
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, 0, 0, value };

    if (host_open(h))
        return;
    test_state_guarded(&a, post, "post");
    a.cfg.spawns = 8;
    host_load(h, &a);
    e.type = test_find_type(h, "post:Mark");
    if (!bridge_spawn(h->w, post, &id, 1)) {
        e.id = id;
        printf("attached %d\n", bridge_write(h->w, post, &e, 1));
    }
    e.type = test_find_type(h, strcmp(h->arg, "hit") ? "post:Mark"
        : "post:Hit");
    printf("read as a value: %d\n", bridge_read_value(h->w, id, e.type,
        (bridge_buffer_t){ value, sizeof(value) }));
    host_close(h);
}
