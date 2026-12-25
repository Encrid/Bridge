/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_area_world.h"

static int64_t get_integer(uint32_t k, uint64_t x, int alt)
{
    if (k == WORLD_WIDTH || k == WORLD_LONE || (k == WORLD_RATIO && alt))
        return ((int32_t)(uint32_t)x);
    if (k == WORLD_SMALL)
        return ((int64_t)(x % 256));
    if (k == WORLD_FLAGS)
        return ((int64_t)(x % 4));
    if (k == WORLD_MODE)
        return ((int64_t)(x % 3));
    if (k == WORLD_SCALE)
        return ((int64_t)(x % 2001) - 1000);
    return ((int64_t)x);
}

static double get_float(uint32_t k, uint64_t x)
{
    if (k == WORLD_SCALE)
        return ((double)((int64_t)(x % 20001) - 10000) / 64.0);
    return ((double)((int64_t)x >> 11) / 1024.0);
}

static void put_want(world_table_t *t, uint32_t k, const bridge_setting_t *s)
{
    double d = s->kind == BRIDGE_FLOAT ? s->v.f : (double)s->v.i;
    float f = (float)d;
    int64_t i = s->kind == BRIDGE_BOOL ? (int64_t)s->v.b : s->v.i;
    int64_t m = 0;

    while (k == WORLD_MODE && s->kind == BRIDGE_STRING && m < 2
        && strcmp(WORLD_MODES[m], s->v.s))
        m++;
    if (k == WORLD_MODE && s->kind == BRIDGE_STRING)
        i = m;
    t->set[k] = true;
    if (k == WORLD_SCALE)
        memcpy(t->want[k], &f, sizeof(f));
    else if (k == WORLD_LETTER)
        t->want[k][0] = 0;
    else if (k == WORLD_RATIO)
        memcpy(t->want[k], &d, sizeof(d));
    else
        memcpy(t->want[k], &i, sizeof(i));
}

static void put_text(world_table_t *t, bridge_setting_t *s, uint32_t k,
    rules_rng_t *r)
{
    char *at = t->text[k == WORLD_PATH];

    world_put_text(at, r, 0, k == WORLD_PATH ? 40 : 15);
    s->kind = BRIDGE_STRING;
    s->v.s = at;
}

/* An array of 1 item takes a list of 1 item, as an array of more does. */
static void put_list(world_table_t *t, bridge_setting_t *s)
{
    t->item = s->v;
    t->list = (bridge_setting_list_t){ BRIDGE_INT, {}, 1, &t->item };
    *s = (bridge_setting_t){ .key = s->key, .kind = BRIDGE_LIST,
        .v = { .l = &t->list } };
}

void world_put_value(world_table_t *t, uint32_t k, rules_rng_t *r, int alt)
{
    bridge_setting_t *s = &t->s[t->count];
    uint64_t x = rules_next(r);

    t->count++;
    *s = (bridge_setting_t){ .key = WORLD_KEY[k].name, .kind = BRIDGE_INT,
        .v = { .i = get_integer(k, x, alt) } };
    if (k == WORLD_VSYNC)
        *s = (bridge_setting_t){ .key = s->key, .kind = BRIDGE_BOOL,
            .v = { .b = (x & 1) != 0 } };
    if ((k == WORLD_SCALE || k == WORLD_RATIO) && !alt)
        *s = (bridge_setting_t){ .key = s->key, .kind = BRIDGE_FLOAT,
            .v = { .f = get_float(k, x) } };
    if (k == WORLD_MODE && alt)
        *s = (bridge_setting_t){ .key = s->key, .kind = BRIDGE_STRING,
            .v = { .s = WORLD_MODES[x % 3] } };
    if (k == WORLD_TITLE || k == WORLD_PATH)
        put_text(t, s, k, r);
    if (k == WORLD_LETTER)
        *s = (bridge_setting_t){ .key = s->key, .kind = BRIDGE_STRING,
            .v = { .s = "" } };
    put_want(t, k, s);
    if (k == WORLD_LONE)
        put_list(t, s);
}
