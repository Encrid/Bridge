/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "cases.h"

static const char ME[] = "shown:shown@0.1.0";

static void spawn_wrong(host_t *h)
{
    uint64_t ids[100] = {};

    printf("spawn: none %d, no list %d, too many %d\n",
        bridge_spawn(h->w, "nope", ids, 1),
        bridge_spawn(h->w, ME, nullptr, 1),
        bridge_spawn(h->w, ME, ids, 100));
    printf("alloc: none %lld, no bytes %lld, too long %lld\n",
        (long long)bridge_alloc(h->w, nullptr, "a", 1),
        (long long)bridge_alloc(h->w, ME, nullptr, 1),
        (long long)bridge_alloc(h->w, ME, ids, 800));
}

static void write_wrong(host_t *h)
{
    static const int32_t pos[2] = { 1, 1 };
    uint32_t p = test_find_type(h, "shown:Pos");
    bridge_edit_t kind[2] = { { BRIDGE_EDIT_ATTACH, p, 0, pos },
        { (enum bridge_edit_kind)9, p, 0, nullptr } };
    bridge_edit_t type[1] = { { BRIDGE_EDIT_DETACH, 999, 0, nullptr } };

    if (!bridge_spawn(h->w, ME, &kind[0].id, 1))
        type[0].id = kind[0].id;

    printf("write: none %d, no list %d, no such type %d, no such kind %d\n",
        bridge_write(h->w, "nope", kind, 1),
        bridge_write(h->w, ME, nullptr, 1),
        bridge_write(h->w, ME, type, 1),
        bridge_write(h->w, ME, kind, 2));
    printf("an empty list %d, tables %d\n", bridge_write(h->w, ME, kind, 0),
        bridge_list_tables(h->w, nullptr, 0));
}

void test_say_refused(host_t *h)
{
    spawn_wrong(h);
    write_wrong(h);
}
