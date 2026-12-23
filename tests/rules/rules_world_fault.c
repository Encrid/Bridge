/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_area_world.h"

static const char *const WORLD_KIND_IS[5] = { "", "a bool", "an integer",
    "a float", "text" };

bool world_kind_no_field(world_run_t *a)
{
    world_table_t t;

    world_make(a, &t, WORLD_KEYS);
    t.text[2][0] = 'q';
    world_put_text(t.text[2] + 1, &a->r, 1, 12);
    world_insert(&t, &a->r, (bridge_setting_t){ .key = t.text[2],
        .kind = BRIDGE_INT, .v = { .i = 1 } });
    snprintf(t.why, sizeof(t.why), "its settings have a key '%s', and "
        "'game:Settings' has no field of that name", t.text[2]);
    return (world_try(a, &t, WORLD_NO_FIELD));
}

static bool try_misfit(world_run_t *a, uint32_t k, uint32_t kind)
{
    world_table_t t;
    bridge_setting_t s = { .key = WORLD_KEY[k].name,
        .kind = (enum bridge_setting_kind)kind, .v = { .i = 1 } };

    if (kind == BRIDGE_FLOAT)
        s.v.f = 1.5;
    if (kind == BRIDGE_STRING)
        s.v.s = "x";
    world_make(a, &t, k);
    world_insert(&t, &a->r, s);
    snprintf(t.why, sizeof(t.why), "its setting '%s' is %s, and the field "
        "it names is %s", s.key, WORLD_KIND_IS[kind], WORLD_KEY[k].is);
    return (world_try(a, &t, WORLD_MISFIT));
}

bool world_kind_misfit(world_run_t *a)
{
    bool ok = true;

    for (uint32_t k = 0; ok && k < WORLD_KEYS; k++)
        for (uint32_t kind = BRIDGE_BOOL; ok && kind <= BRIDGE_STRING; kind++)
            if (!(WORLD_KEY[k].takes & 1u << kind))
                ok = try_misfit(a, k, kind);
    return (ok);
}

bool world_kind_range(world_run_t *a)
{
    static const uint32_t keys[2] = { WORLD_WIDTH, WORLD_SMALL };
    static const int64_t edge[2][2] = { { INT32_MIN, INT32_MAX },
        { 0, UINT8_MAX } };
    world_table_t t;
    int64_t v;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++) {
        v = rules_below(&a->r, 2) ? edge[i][1] + 1 + rules_below(&a->r, 1u
            << 20) : edge[i][0] - 1 - rules_below(&a->r, 1u << 20);
        world_make(a, &t, keys[i]);
        world_insert(&t, &a->r, (bridge_setting_t){
            .key = WORLD_KEY[keys[i]].name, .kind = BRIDGE_INT,
            .v = { .i = v } });
        snprintf(t.why, sizeof(t.why), "its setting '%s' is %lld, which the "
            "field it names cannot hold", WORLD_KEY[keys[i]].name,
            (long long)v);
        ok = world_try(a, &t, WORLD_RANGE);
    }
    return (ok);
}

bool world_kind_beyond(world_run_t *a)
{
    world_table_t t;
    int64_t v = rules_below(&a->r, 2) ? 128 + rules_below(&a->r, 1u << 20)
        : -129 - (int64_t)rules_below(&a->r, 1u << 20);

    world_make(a, &t, WORLD_MODE);
    world_insert(&t, &a->r, (bridge_setting_t){ .key = "mode",
        .kind = BRIDGE_INT, .v = { .i = v } });
    snprintf(t.why, sizeof(t.why), "its setting 'mode' is %lld, which the "
        "enum of the field it names cannot hold", (long long)v);
    return (world_try(a, &t, WORLD_BEYOND));
}
