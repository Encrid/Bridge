/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char POST[] = "post:post@0.1.0";

static void say_read(host_t *h, const char *when)
{
    uint32_t hits[16] = {};
    int count = bridge_read_messages(h->w, test_find_type(h, "post:Hit"),
        hits, sizeof(hits));
    bridge_budget_t used = {};
    bridge_budget_t most = {};
    uint32_t sum = 0;

    for (int i = 0; i < count && i < 8; i++)
        sum += hits[2 * i + 1];
    (void)bridge_usage(h->w, &used, &most);
    printf("read %s: %d sum %u, messages %lld, most %lld\n", when, count, sum,
        (long long)used.messages, (long long)most.messages);
}

static void run_update(host_t *h, const char *when)
{
    if (bridge_run_phase(h->w, "update"))
        printf("update %s: refused\n", when);
    say_read(h, when);
}

static void say_odd_reads(host_t *h)
{
    uint32_t one[2] = {};
    uint32_t hit = test_find_type(h, "post:Hit");

    printf("read short: %d, none: %d, a component: %d, past: %d\n",
        bridge_read_messages(h->w, hit, one, 4),
        bridge_read_messages(h->w, hit, nullptr, 0),
        bridge_read_messages(h->w, test_find_type(h, "post:Mark"), one, 8),
        bridge_read_messages(h->w, 999, one, 8));
    printf("a message read as a value: %d\n", bridge_read_value(h->w, 1,
        hit, (bridge_buffer_t){ one, 8 }));
}

static void send_with_a_skip(host_t *h, bridge_edit_t send)
{
    uint64_t gone = 0;
    bridge_edit_t list[2] = { send };

    printf("spawned %d\n", bridge_spawn(h->w, POST, &gone, 1));
    list[1] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, gone, nullptr };
    printf("gone %d\n", bridge_write(h->w, POST, &list[1], 1));
    list[1] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, test_find_type(h,
        "post:Mark"), gone, nullptr };
    if (!strcmp(h->arg, "host-skip-two"))
        list[0] = list[1];
    printf("host send with a skip: %d\n", bridge_write(h->w, POST, list,
        2));
}

static void send_from_host(host_t *h)
{
    static uint8_t big[2048];
    uint32_t value[2] = { 9, 40 };
    bridge_edit_t e = { BRIDGE_EDIT_SEND, test_find_type(h, "post:Hit"), 0,
        value };

    if (!strcmp(h->arg, "host-id"))
        e.id = 1;
    if (!strcmp(h->arg, "host-tag"))
        e = (bridge_edit_t){ BRIDGE_EDIT_SEND, test_find_type(h,
            "post:Ping"), 0, nullptr };
    if (!strcmp(h->arg, "post-big"))
        e = (bridge_edit_t){ BRIDGE_EDIT_SEND, test_find_type(h, "post:Big"),
            0, big };
    if (!strncmp(h->arg, "host-skip", 9)) {
        send_with_a_skip(h, e);
        return;
    }
    printf("host send: %d\n", bridge_write(h->w, POST, &e, 1));
    say_read(h, "after the host send");
}

void test_hold_post(host_t *h)
{
    bool small = !strcmp(h->arg, "spans") || !strcmp(h->arg, "post-near");
    const char *file = small ? "post-many" : "post";
    bridge_artifact_t a;

    if (!strcmp(h->arg, "none"))
        h->cfg.budget.messages = BRIDGE_NONE;
    if (host_open(h))
        return;
    if (!strncmp(h->arg, "post-", 5))
        file = h->arg;
    test_state_guarded(&a, POST, file);
    a.cfg.spawns = 8;
    if (small)
        a.cfg.spans = 1024;
    if (!strcmp(h->arg, "post-big"))
        a.cfg.scratch = 1024;
    host_load(h, &a);
    run_update(h, "at one");
    say_odd_reads(h);
    run_update(h, "at two");
    run_update(h, "at three");
    send_from_host(h);
    host_unload(h, POST);
    say_read(h, "after the unload");
    host_close(h);
}
