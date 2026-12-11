/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "shown:shown@0.1.0";

static void say_lit(host_t *h)
{
    bridge_table_row_t rows[8];
    bridge_column_t lit;
    uint32_t type = test_find_type(h, "shown:Lit");
    uint32_t count;
    int n = bridge_list_tables(h->w, rows, 8);

    for (int i = 0; i < n && i < 8; i++) {
        if (bridge_read_column(h->w, rows[i].table, type, &lit) != 1)
            continue;
        memcpy(&count, (const uint8_t *)lit.base - 12, 4);
        printf("lit rows %u bits %llu on %u\n", lit.rows,
            (unsigned long long)lit.bits[0], count);
    }
}

void test_say_toggle(host_t *h)
{
    static const int32_t pos[2] = { 11, 0 };
    bool on = !strcmp(h->arg, "toggle-on");
    uint64_t id = 0;
    uint32_t lit = test_find_type(h, "shown:Lit");
    bridge_edit_t edits[3] = {
        { BRIDGE_EDIT_ATTACH, test_find_type(h, "shown:Pos"), 0, pos },
        { BRIDGE_EDIT_ATTACH, lit, 0, nullptr },
        { BRIDGE_EDIT_TOGGLE, lit, 0, &on } };

    if (!strcmp(h->arg, "toggle-refused"))
        edits[2].type = edits[0].type;
    printf("spawned %d\n", bridge_spawn(h->w, ME, &id, 1));
    for (int i = 0; i < 3; i++)
        edits[i].id = id;
    printf("toggled %d\n", bridge_write(h->w, ME, edits, 3));
    say_lit(h);
}

static int toggle_none(host_t *h, bridge_edit_t *edits, uint32_t count)
{
    uint64_t id = 0;

    if (bridge_spawn(h->w, ME, &id, 1))
        return (-1);
    for (uint32_t i = 0; i < count; i++)
        edits[i].id = edits[i].id ? id : 0;
    return (bridge_write(h->w, ME, edits, count));
}

void test_say_toggle_none(host_t *h)
{
    static const bool on = true;
    uint32_t lit = test_find_type(h, "shown:Lit");
    uint32_t pos = test_find_type(h, "shown:Pos");
    bridge_edit_t unheld[2] = { { BRIDGE_EDIT_ATTACH, pos, 1, nullptr },
        { BRIDGE_EDIT_TOGGLE, lit, 1, nullptr } };
    bridge_edit_t dead[3] = { { BRIDGE_EDIT_ATTACH, pos, 1, nullptr },
        { BRIDGE_EDIT_DESTROY, 0, 1, nullptr },
        { BRIDGE_EDIT_TOGGLE, lit, 1, &on } };
    bridge_edit_t bare[1] = { { BRIDGE_EDIT_TOGGLE, lit, 1, &on } };
    bridge_edit_t nobody[1] = { { BRIDGE_EDIT_TOGGLE, lit, 0, &on } };

    printf("unheld %d, ", toggle_none(h, unheld, 2));
    printf("dead %d, ", toggle_none(h, dead, 3));
    printf("bare %d, ", toggle_none(h, bare, 1));
    printf("nobody %d\n", toggle_none(h, nobody, 1));
    say_lit(h);
}

void test_say_spawn_more(host_t *h)
{
    static bridge_edit_t edits[24];
    uint64_t ids[24] = {};
    uint32_t pos = test_find_type(h, "shown:Pos");
    int spawned[3];

    for (int i = 0; i < 3; i++)
        spawned[i] = bridge_spawn(h->w, ME, ids + 8 * i, 8);
    printf("spawned %d %d %d, none %d\n", spawned[0], spawned[1],
        spawned[2], bridge_spawn(h->w, ME, ids, 0));
    for (int i = 0; i < 24; i++)
        edits[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, pos, ids[i],
            nullptr };
    printf("written %d\n", bridge_write(h->w, ME, edits, 24));
    test_say_tables(h);
}
