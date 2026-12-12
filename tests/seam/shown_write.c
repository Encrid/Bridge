/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "shown:shown@0.1.0";

static void spawn_and_alloc(host_t *h, uint64_t *ids)
{
    printf("spawned %d", bridge_spawn(h->w, ME, ids, 2));
    printf(" ids %s\n", ids[0] && ids[1] && ids[0] != ids[1] ? "two"
        : "bad");
    printf("alloc %s, empty alloc %s\n",
        bridge_alloc(h->w, ME, "yo", 2) > 0 ? "set" : "bad",
        bridge_alloc(h->w, ME, nullptr, 0) > 0 ? "set" : "bad");
}

static bridge_edit_t edit(enum bridge_edit_kind kind, uint32_t type,
    uint64_t id, const void *value)
{
    return ((bridge_edit_t){ kind, type, id, value });
}

static void stage_label(uint8_t *label)
{
    bridge_text_t text = { sizeof(text), 2, 0, 0 };

    memcpy(label, &text, sizeof(text));
    memcpy(label + sizeof(text), "yo", 2);
}

static void write_first(host_t *h, const uint64_t *ids)
{
    static const int32_t pos[2][2] = { { 7, 8 }, { 9, 9 } };
    static const int32_t on = 1;
    uint8_t label[sizeof(bridge_text_t) + 2];
    uint32_t p = test_find_type(h, "shown:Pos");
    bridge_edit_t edits[5] = {
        edit(BRIDGE_EDIT_ATTACH, p, ids[0], pos[0]),
        edit(BRIDGE_EDIT_ATTACH, test_find_type(h, "shown:Mark"), ids[0],
            nullptr),
        edit(BRIDGE_EDIT_ATTACH, p, ids[1], pos[1]),
        edit(BRIDGE_EDIT_ATTACH, test_find_type(h, "shown:Lit"), ids[1], &on),
        edit(BRIDGE_EDIT_ATTACH, test_find_type(h, "shown:Label"), ids[1],
            label) };

    stage_label(label);
    printf("first write %d\n", bridge_write(h->w, ME, edits, 5));
}

static void write_second(host_t *h, const uint64_t *ids)
{
    static const bridge_text_t none = {};
    static const bridge_text_t empty = { sizeof(empty), 0, 0, 0 };
    uint32_t label = test_find_type(h, "shown:Label");
    bridge_edit_t edits[4] = {
        edit(BRIDGE_EDIT_ATTACH, label, ids[0], &none),
        edit(BRIDGE_EDIT_ATTACH, label, ids[0], &empty),
        edit(BRIDGE_EDIT_DESTROY, 0, ids[0], nullptr),
        edit(BRIDGE_EDIT_DETACH, test_find_type(h, "shown:Lit"), ids[1],
            nullptr) };

    printf("second write %d\n", bridge_write(h->w, ME, edits, 4));
}

void test_say_write(host_t *h)
{
    uint64_t ids[2] = {};

    spawn_and_alloc(h, ids);
    write_first(h, ids);
    test_say_tables(h);
    write_second(h, ids);
    test_say_tables(h);
    test_say_text(h);
}
