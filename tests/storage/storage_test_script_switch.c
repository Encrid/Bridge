/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "storage_test.h"

static void switch_see(bridge_world_t *w, bool on)
{
    bridge_system_row_t rows[32];
    int n = bridge_list_systems(w, rows, 32);

    for (int i = 0; i < n && i < 32; i++) {
        if (!strcmp(rows[i].name, "see"))
            printf("see %s: %d\n", on ? "on" : "off",
                bridge_set_system(w, (uint32_t)i, on));
    }
}

bool storage_test_script_switch(storage_test_t *t, const char *step)
{
    if (!strcmp(step, "seeoff"))
        switch_see(t->w, false);
    else if (!strcmp(step, "seeon"))
        switch_see(t->w, true);
    else if (!strcmp(step, "agebelow")) {
        t->w->ticks += 2'147'483'648u - 64u;
        printf("age: ticks %u\n", t->w->ticks);
    } else
        return (false);
    return (true);
}
