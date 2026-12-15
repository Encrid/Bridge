/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "shown:shown@0.1.0";

static void say_name(host_t *h, uint32_t type)
{
    alignas(8) uint8_t room[512];
    const bridge_description_t *d = (const void *)room;

    if (bridge_describe(h->w, nullptr, type, (bridge_buffer_t){ room,
        sizeof(room) }) > 0)
        printf(" %.*s", (int)d->declaration.name_len,
            (const char *)room + d->declaration.name);
}

static void say_changes(host_t *h, uint32_t since)
{
    bridge_changed_t c[16];
    int counted = bridge_read_changes(h->w, since, nullptr, 0);
    int first = bridge_read_changes(h->w, since, c, 1);
    int n = bridge_read_changes(h->w, since, c, 16);

    printf("counted %d %d\n", counted, first);
    printf("changes %d:", n);
    for (int i = 0; i < n && i < 16; i++) {
        printf(" [%s", c[i].table ? "table" : "apart");
        if (c[i].type == BRIDGE_CHANGED_ROWS)
            printf(" rows");
        else
            say_name(h, c[i].type);
        printf("]");
    }
    printf("\n");
}

static uint32_t write_one(host_t *h, enum bridge_edit_kind kind,
    uint64_t id)
{
    static const int32_t pos[2] = { 5, 6 };
    bridge_edit_t e[2] = {
        { kind, test_find_type(h, "shown:Pos"), id, pos },
        { kind, test_find_type(h, "shown:Near"), id, pos } };
    int64_t before = bridge_read_tick(h->w);
    int count = kind == BRIDGE_EDIT_DESTROY ? 1 : 2;

    printf("write %d\n", bridge_write(h->w, ME, e, count));
    printf("tick grew %s\n", bridge_read_tick(h->w) > before ? "yes" : "no");
    return ((uint32_t)before);
}

static void say_all(host_t *h)
{
    uint64_t id = 0;
    uint32_t made;
    uint32_t now;

    (void)bridge_spawn(h->w, ME, &id, 1);
    made = write_one(h, BRIDGE_EDIT_ATTACH, id);
    now = (uint32_t)bridge_read_tick(h->w);
    if (!strcmp(h->arg, "since-write"))
        say_changes(h, made);
    if (!strcmp(h->arg, "since-now"))
        say_changes(h, now);
    if (!strcmp(h->arg, "destroy")) {
        now = write_one(h, BRIDGE_EDIT_DESTROY, id);
        say_changes(h, now);
    }
}

void test_shown_changes(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    h->cfg.track_changes = strcmp(h->arg, "off") ? BRIDGE_TRUE
        : BRIDGE_FALSE;
    if (host_open(h))
        return;
    host_state_guarded(&a, ME, "shown");
    a.cfg.spawns = 8;
    a.cfg.persistent = 256;
    host_load(h, &a);
    test_state_guarded(&a, "chat:first@0.1.0", "chat");
    host_load(h, &a);
    if (!strcmp(h->arg, "off"))
        printf("changes %d\n", bridge_read_changes(h->w, 0, nullptr, 0));
    else
        say_all(h);
    host_close(h);
}
