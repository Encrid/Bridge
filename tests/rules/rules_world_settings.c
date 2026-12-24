/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_world.h"

static const world_kind_fn_t WORLD_KINDS_RUN[WORLD_KINDS] = {
    world_kind_none, world_kind_valid, world_kind_taken, world_kind_unset,
    world_kind_undeclared, world_kind_table, world_kind_no_field,
    world_kind_misfit, world_kind_range, world_kind_beyond, world_kind_name,
    world_kind_long, world_kind_heap
};

static void read_flag(world_run_t *a, const char *flag)
{
    a->focus = -1;
    a->swap = flag && !strcmp(flag, "swap");
    for (uint32_t k = 0; flag && k < WORLD_KINDS; k++)
        if (!strcmp(flag, WORLD_KIND[k]))
            a->focus = (int)k;
}

static bool say_reach(world_run_t *a)
{
    bool ok = true;

    for (uint32_t k = 0; k < WORLD_KINDS; k++) {
        if (a->focus >= 0 && a->focus != (int)k)
            continue;
        printf("settings: seed %llu: %s reached %u\n",
            (unsigned long long)a->t->seed, WORLD_KIND[k], a->reached[k]);
        if (!a->reached[k])
            ok = world_fail(a->t, "the kind %s was not reached",
                WORLD_KIND[k]);
    }
    return (ok);
}

static void make_heap(world_run_t *a, world_table_t *t, char *path,
    uint32_t heap)
{
    world_make(a, t, WORLD_PATH);
    world_put_text(path, &a->r, heap + 1, heap + 64);
    world_insert(t, &a->r, (bridge_setting_t){ .key = "path",
        .kind = BRIDGE_STRING, .v = { .s = path } });
    snprintf(t->why, sizeof(t->why), "its settings hold %u bytes of text, "
        "and [budget] heap of %u bytes has no room for them",
        ((uint32_t)strlen(path) + 7u) & ~7u, heap);
}

bool world_kind_heap(world_run_t *a)
{
    world_table_t t;
    char path[400];
    uint32_t heap = 16 * (1 + rules_below(&a->r, 16));

    make_heap(a, &t, path, heap);
    return (world_alone(a, &t, WORLD_HEAP, heap));
}

bool rules_settings(rules_try_t *t)
{
    world_run_t a = { .t = t, .r = { t->seed * 0x9e3779b97f4a7c15ull + 1 } };
    bool ok = true;

    read_flag(&a, t->flag);
    world_set_host(&a.h);
    a.h.w = bridge_create(&a.h.cfg, a.h.sink, nullptr);
    if (!a.h.w)
        return (world_fail(t, "no world: %s", world_heard()));
    for (uint32_t k = 0; ok && k < WORLD_KINDS; k++)
        if (a.focus < 0 || a.focus == (int)k)
            ok = WORLD_KINDS_RUN[k](&a);
    (void)bridge_destroy(a.h.w);
    return (say_reach(&a) && ok);
}
