/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "husk:twin@0.1.0";

static int make_husk(host_t *h, uint64_t *ids)
{
    uint32_t body = test_find_type(h, "husk:Body");
    uint32_t handle = test_find_type(h, "husk:Handle");
    bridge_edit_t made[4] = { { BRIDGE_EDIT_ATTACH, body, 0, nullptr },
        { BRIDGE_EDIT_ATTACH, handle, 0, nullptr },
        { BRIDGE_EDIT_ATTACH, body, 0, nullptr },
        { BRIDGE_EDIT_ATTACH, handle, 0, nullptr } };
    bridge_edit_t gone = { BRIDGE_EDIT_DESTROY, 0, 0, nullptr };

    if (bridge_spawn(h->w, ME, ids, 2))
        return (-1);
    for (int i = 0; i < 4; i++)
        made[i].id = ids[i / 2];
    printf("made %d\n", bridge_write(h->w, ME, made, 4));
    gone.id = ids[0];
    return (bridge_write(h->w, ME, &gone, 1));
}

static void write_husk(host_t *h, const uint64_t *ids)
{
    bridge_edit_t edit = { BRIDGE_EDIT_DESTROY, 0, ids[0], nullptr };

    if (!strcmp(h->arg, "husk-attach")) {
        edit.kind = BRIDGE_EDIT_ATTACH;
        edit.type = test_find_type(h, "husk:Body");
    }
    if (!strcmp(h->arg, "husk-detach")) {
        edit.kind = BRIDGE_EDIT_DETACH;
        edit.type = test_find_type(h, "husk:Handle");
    }
    printf("%s %d\n", h->arg, bridge_write(h->w, ME, &edit, 1));
}

static void say_rows(host_t *h)
{
    bridge_table_row_t rows[8];
    int n = bridge_list_tables(h->w, rows, 8);

    printf("tables %d:", n);
    for (int i = 0; i < n && i < 8; i++)
        printf(" %u x %d", rows[i].rows,
            bridge_table_types(h->w, rows[i].table, nullptr, 0));
    printf("\n");
}

void test_write_husk(host_t *h)
{
    bridge_artifact_t a;
    uint64_t ids[2] = {};

    h->cfg.backend_count = 1;
    if (host_open(h))
        return;
    test_state_guarded_minting(&a, ME, "husk-twin");
    host_load(h, &a);
    printf("husked %d\n", make_husk(h, ids));
    write_husk(h, ids);
    say_rows(h);
    host_close(h);
}
