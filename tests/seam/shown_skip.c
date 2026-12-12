/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "shown:shown@0.1.0";

static int write_one(host_t *h, uint32_t kind, uint32_t type, uint64_t id)
{
    bridge_edit_t edit = { kind, type, id, nullptr };

    return (bridge_write(h->w, ME, &edit, 1));
}

static int write_after_destroy(host_t *h, uint32_t pos, uint64_t id)
{
    bridge_edit_t edits[2] = { { BRIDGE_EDIT_DESTROY, 0, id, nullptr },
        { BRIDGE_EDIT_ATTACH, pos, id, nullptr } };

    return (bridge_write(h->w, ME, edits, 2));
}

void test_say_skip(host_t *h)
{
    uint32_t pos = test_find_type(h, "shown:Pos");
    uint64_t ids[3] = {};
    bridge_edit_t made[3];
    uint64_t target;

    printf("spawned %d\n", bridge_spawn(h->w, ME, ids, 3));
    for (int i = 0; i < 3; i++)
        made[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, pos, ids[i], nullptr };
    printf("made %d\n", bridge_write(h->w, ME, made, 3));
    target = strcmp(h->arg, "skip-dead") ? ids[0] : ids[1];
    printf("gone %d\n", write_one(h, BRIDGE_EDIT_DESTROY, 0, ids[1]));
    printf("attach %d, ", write_one(h, BRIDGE_EDIT_ATTACH, pos, target));
    printf("detach %d, ", write_one(h, BRIDGE_EDIT_DETACH, pos, target));
    printf("destroy %d\n", write_one(h, BRIDGE_EDIT_DESTROY, 0, target));
    printf("after its destroy %d\n", write_after_destroy(h, pos, ids[2]));
    test_say_tables(h);
}
