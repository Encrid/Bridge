/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "storage_test.h"

static void say_tables(bridge_world_t *w)
{
    bridge_table_row_t rows[16];
    int n = bridge_list_tables(w, rows, 16);

    printf("tables:");
    for (int i = 0; i < n && i < 16; i++)
        printf(" %u/%u", rows[i].table, rows[i].rows);
    printf("\n");
}

static void say_profile(bridge_world_t *w)
{
    bridge_profile_row_t rows[32];
    int n = bridge_profile(w, rows, 32);

    for (int i = 0; i < n && i < 32; i++) {
        if (strstr(rows[i].name, "idlefail"))
            printf("profile: %s calls %llu\n", rows[i].name,
                (unsigned long long)rows[i].calls);
    }
}

static uint32_t script_tick;

static void say_changes(bridge_world_t *w)
{
    bridge_changed_t items[16];
    int n = bridge_read_changes(w, script_tick, items, 16);
    uint32_t columns = 0;

    for (int i = 0; i < n && i < 16; i++)
        columns += items[i].table && items[i].type != BRIDGE_CHANGED_ROWS;
    printf("changes: columns %u\n", columns);
}

static void reload_marks(bridge_world_t *w)
{
    bridge_artifact_t a = storage_test_script_module();

    printf("reload: %d\n", bridge_reload(w, &a, 1));
}

bool storage_test_script_world(storage_test_t *t, const char *step)
{
    if (!strcmp(step, "age")) {
        t->w->ticks += 2'147'483'648u;
        printf("age: ticks %u\n", t->w->ticks);
    } else if (!strcmp(step, "ids"))
        say_tables(t->w);
    else if (!strcmp(step, "profile"))
        say_profile(t->w);
    else if (!strcmp(step, "reload"))
        reload_marks(t->w);
    else if (!strcmp(step, "trace"))
        storage_test_script_trace(t);
    else if (!strcmp(step, "names"))
        storage_test_script_names(t);
    else if (!strcmp(step, "keep"))
        t->w->table_keep = 9;
    else if (!strcmp(step, "tick"))
        script_tick = (uint32_t)bridge_read_tick(t->w);
    else if (!strcmp(step, "changes"))
        say_changes(t->w);
    else
        return (false);
    return (true);
}
