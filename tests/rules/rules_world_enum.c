/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_world.h"

bool world_kind_name(world_run_t *a)
{
    world_table_t t;

    world_make(a, &t, WORLD_MODE);
    t.text[2][0] = 'Q';
    world_put_text(t.text[2] + 1, &a->r, 1, 12);
    world_insert(&t, &a->r, (bridge_setting_t){ .key = "mode",
        .kind = BRIDGE_STRING, .v = { .s = t.text[2] } });
    snprintf(t.why, sizeof(t.why), "its setting 'mode' is '%s', which the "
        "enum of the field it names has no constant for", t.text[2]);
    return (world_try(a, &t, WORLD_NAME));
}

bool world_kind_long(world_run_t *a)
{
    world_table_t t;

    world_make(a, &t, WORLD_TITLE);
    world_put_text(t.text[2], &a->r, 16, 40);
    world_insert(&t, &a->r, (bridge_setting_t){ .key = "title",
        .kind = BRIDGE_STRING, .v = { .s = t.text[2] } });
    snprintf(t.why, sizeof(t.why), "its setting 'title' is %u bytes of text, "
        "and the field it names holds 16 with the zero that ends it",
        (uint32_t)strlen(t.text[2]));
    return (world_try(a, &t, WORLD_LONG));
}

bool world_kind_table(world_run_t *a)
{
    world_table_t t;

    world_make(a, &t, WORLD_KEYS);
    t.file = "settings-table";
    snprintf(t.why, sizeof(t.why), "its config is 'game:Settings', which is "
        "not declared a singleton");
    return (world_alone(a, &t, WORLD_TABLE, 4096));
}

static bool try_undeclared(world_run_t *a, const char *name)
{
    world_table_t t;

    world_make(a, &t, WORLD_KEYS);
    t.config = name;
    snprintf(t.why, sizeof(t.why), "its config is '%s', which is not a "
        "struct its init declared", name);
    return (world_try(a, &t, WORLD_UNDECLARED));
}

bool world_kind_undeclared(world_run_t *a)
{
    static const char *const declared[2] = { "game:mode_t", "game:flags_t" };
    char nope[32];

    snprintf(nope, sizeof(nope), "game:Nope%u", rules_below(&a->r, 1000));
    return (try_undeclared(a, declared[rules_below(&a->r, 2)])
        && try_undeclared(a, nope));
}
