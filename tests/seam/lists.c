/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static void say_heap(host_t *h, const char *when)
{
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    (void)bridge_usage(h->w, &used, &most);
    printf("heap %s: %lld, most %lld\n", when, (long long)used.heap,
        (long long)most.heap);
}

static void say_fields(host_t *h)
{
    alignas(8) uint8_t room[512];
    const bridge_description_t *d = (const void *)room;
    const bridge_field_t *f;
    int64_t size = bridge_describe(h->w, "bag:Bag", 0,
        (bridge_buffer_t){ room, sizeof(room) });

    if (size <= 0 || size > (int64_t)sizeof(room))
        return;
    f = (const void *)(room + d->fields);
    for (uint32_t i = 0; i < d->field_count; i++)
        printf("field %.*s at %u count %u kind %u of %.*s\n",
            (int)f[i].name_len, (const char *)room + f[i].name, f[i].offset,
            f[i].count, (unsigned)f[i].kind, (int)f[i].type_len,
            (const char *)room + f[i].type);
}

static int64_t pick_heap(const char *arg)
{
    if (!strcmp(arg, "none"))
        return (BRIDGE_NONE);
    return (strcmp(arg, "full") ? 4096 : 64);
}

static void reload_bag(host_t *h, bridge_artifact_t *a)
{
    test_state_guarded(a, "bag:bag@0.1.0", strcmp(h->arg, "again") ? h->arg
        : "bag");
    a->cfg.spawns = 8;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    host_reload(h, a);
    host_run_frames(h, 1);
}

void test_hold_lists(host_t *h)
{
    bool reloads = !strcmp(h->arg, "again") || !strcmp(h->arg, "bag-drop")
        || !strcmp(h->arg, "bag-room");
    bridge_artifact_t a;

    h->cfg.budget.heap = pick_heap(h->arg);
    if (!strncmp(h->arg, "bag-nested-", 11))
        h->cfg.budget.references = 16;
    if (host_open(h))
        return;
    test_state_guarded(&a, "bag:bag@0.1.0", !strncmp(h->arg, "bag-", 4)
        && !reloads ? h->arg : "bag");
    a.cfg.spawns = 8;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_load(h, &a);
    say_fields(h);
    host_run_frames(h, 3);
    say_heap(h, "at three");
    host_run_frames(h, 2);
    say_heap(h, "at five");
    if (reloads)
        reload_bag(h, &a);
    host_unload(h, "bag:bag@0.1.0");
    host_run_frames(h, 1);
    say_heap(h, "after the unload");
    host_close(h);
}
