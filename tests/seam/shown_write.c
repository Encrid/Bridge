/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "shown:shown@0.1.0";

static int64_t spawn_and_alloc(host_t *h, uint64_t *ids)
{
    const char *bytes = nullptr;
    int64_t at;

    printf("spawned %d", bridge_spawn(h->w, ME, ids, 2));
    printf(" ids %s\n", ids[0] && ids[1] && ids[0] != ids[1] ? "two"
        : "bad");
    at = bridge_alloc(h->w, ME, "yo", 2);
    printf("alloc %s, text %s, empty alloc %s\n", at > 0 ? "set" : "bad",
        bridge_read_text(h->w, (uint32_t)at, 2, &bytes) == 1
            && !memcmp(bytes, "yo", 2) ? "yo" : "bad",
        bridge_alloc(h->w, ME, nullptr, 0) > 0 ? "set" : "bad");
    return (at);
}

static bridge_edit_t edit(enum bridge_edit_kind kind, uint32_t type,
    uint64_t id, const void *value)
{
    return ((bridge_edit_t){ kind, type, id, value });
}

static void write_first(host_t *h, const uint64_t *ids, int64_t at)
{
    static const int32_t pos[2][2] = { { 7, 8 }, { 9, 9 } };
    static const int32_t on = 1;
    uint32_t label[2] = { (uint32_t)at, 2 };
    uint32_t p = test_find_type(h, "shown:Pos");
    bridge_edit_t edits[5] = {
        edit(BRIDGE_EDIT_ATTACH, p, ids[0], pos[0]),
        edit(BRIDGE_EDIT_ATTACH, test_find_type(h, "shown:Mark"), ids[0],
            nullptr),
        edit(BRIDGE_EDIT_ATTACH, p, ids[1], pos[1]),
        edit(BRIDGE_EDIT_ATTACH, test_find_type(h, "shown:Lit"), ids[1], &on),
        edit(BRIDGE_EDIT_ATTACH, test_find_type(h, "shown:Label"), ids[1],
            label) };

    printf("first write %d\n", bridge_write(h->w, ME, edits, 5));
}

static void write_second(host_t *h, const uint64_t *ids)
{
    bridge_edit_t edits[2] = {
        edit(BRIDGE_EDIT_DESTROY, 0, ids[0], nullptr),
        edit(BRIDGE_EDIT_DETACH, test_find_type(h, "shown:Lit"), ids[1],
            nullptr) };

    printf("second write %d\n", bridge_write(h->w, ME, edits, 2));
}

void test_say_write(host_t *h)
{
    uint64_t ids[2] = {};
    int64_t at = spawn_and_alloc(h, ids);

    write_first(h, ids, at);
    test_say_tables(h);
    write_second(h, ids);
    test_say_tables(h);
    test_say_text(h);
}
