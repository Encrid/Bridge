/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_area_world.h"

static void put(world_table_t *t, uint32_t k, enum bridge_setting_kind kind,
    bridge_value_t v)
{
    t->s[t->count] = (bridge_setting_t){ .key = WORLD_KEY[k].name,
        .kind = kind, .v = v };
    t->count++;
}

void world_make_log(world_table_t *t, rules_rng_t *r)
{
    uint64_t x = rules_next(r);
    int64_t mode = rules_below(r, 3);
    int64_t small = 1 + rules_below(r, 255);
    double scale = rules_below(r, 401) / 4.0;
    double ratio = rules_below(r, 1000000);

    world_put_text(t->text[0], r, 1, 15);
    world_put_text(t->text[1], r, 1, 40);
    put(t, WORLD_VSYNC, BRIDGE_BOOL, (bridge_value_t){ .b = (x & 1) != 0 });
    put(t, WORLD_WIDTH, BRIDGE_INT, (bridge_value_t){ .i = (int32_t)x });
    put(t, WORLD_SCALE, BRIDGE_FLOAT, (bridge_value_t){ .f = scale });
    put(t, WORLD_MODE, BRIDGE_INT, (bridge_value_t){ .i = mode });
    put(t, WORLD_TITLE, BRIDGE_STRING, (bridge_value_t){ .s = t->text[0] });
    put(t, WORLD_PATH, BRIDGE_STRING, (bridge_value_t){ .s = t->text[1] });
    put(t, WORLD_SMALL, BRIDGE_INT, (bridge_value_t){ .i = small });
    put(t, WORLD_FLAGS, BRIDGE_INT, (bridge_value_t){ .i = (x >> 32) % 4 });
    put(t, WORLD_RATIO, BRIDGE_FLOAT, (bridge_value_t){ .f = ratio });
    put(t, WORLD_BIG, BRIDGE_INT, (bridge_value_t){ .i = (int64_t)~x });
}

void world_want_log(const world_table_t *t, world_want_t *w)
{
    const bridge_setting_t *s = t->s;

    *w = (world_want_t){ { "vsync width", "scale mode", t->text[0],
        t->text[1], "flags ratio", "big", "path at" }, {
        { s[WORLD_VSYNC].v.b, (uint32_t)s[WORLD_WIDTH].v.i },
        { (uint32_t)((float)s[WORLD_SCALE].v.f * 100.0f),
            (uint32_t)s[WORLD_MODE].v.i },
        { (uint32_t)s[WORLD_SMALL].v.i, 0 }, {},
        { (uint32_t)s[WORLD_FLAGS].v.i, (uint32_t)s[WORLD_RATIO].v.f },
        { (uint32_t)((uint64_t)s[WORLD_BIG].v.i >> 32), 0 }, {} } };
}
