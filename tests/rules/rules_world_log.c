/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_world.h"

static bool check_line(world_run_t *a, const world_want_t *w, uint32_t j,
    const char *identity)
{
    const world_line_t *l = world_get_line(j);
    const world_line_t *first = world_get_line(j - j % WORLD_EACH);
    const char *text = w->text[j % WORLD_EACH];
    const uint32_t *arg = w->arg[j % WORLD_EACH];
    uint8_t level = a->swap ? 7 : 6;

    if (strcmp(l->identity, identity) || strcmp(l->system, "show"))
        return (world_fail(a->t, "line %u: told by %s/%s", j, l->identity,
            l->system));
    if (l->len != strlen(text) || memcmp(l->text, text, strlen(text)))
        return (world_fail(a->t, "line %u: %u bytes of text, and not '%s'",
            j, l->len, text));
    if (l->level != level || l->arg[1] != arg[1]
        || (j % WORLD_EACH != 6 && l->arg[0] != arg[0]))
        return (world_fail(a->t, "line %u: level %u, numbers %u %u", j,
            l->level, l->arg[0], l->arg[1]));
    if (l->barriers != first->barriers || (j >= WORLD_EACH
        && l->barriers <= world_get_line(j - WORLD_EACH)->barriers))
        return (world_fail(a->t, "line %u: after barrier %u", j,
            l->barriers));
    return (true);
}

static bool check_lines(world_run_t *a, const world_want_t *w,
    const char *identity, uint32_t frames)
{
    uint32_t count = world_count_lines();
    bool ok = true;

    printf("log: seed %llu: %u lines in %u frames\n",
        (unsigned long long)a->t->seed, count, frames);
    if (count != frames * WORLD_EACH)
        return (world_fail(a->t, "%u lines, and %u frames tell %u", count,
            frames, frames * WORLD_EACH));
    for (uint32_t j = 0; ok && j < count; j++)
        ok = check_line(a, w, j, identity);
    return (ok);
}

static bool load_log(world_run_t *a, const world_table_t *tab)
{
    bridge_artifact_t art;

    world_set_host(&a->h);
    a->h.w = bridge_create(&a->h.cfg, a->h.sink, nullptr);
    if (!a->h.w)
        return (world_fail(a->t, "no world: %s", world_heard()));
    host_state_guarded(&art, tab->identity, "settings");
    art.cfg.spawns = 32;
    art.cfg.persistent = 64;
    art.cfg.config = "game:Settings";
    art.cfg.settings = tab->s;
    art.cfg.setting_count = tab->count;
    if (!bridge_load(a->h.w, &art))
        return (true);
    return (world_fail(a->t, "the module did not load: %s", world_heard()));
}

bool rules_log(rules_try_t *t)
{
    world_run_t a = { .t = t, .r = { t->seed * 0x9e3779b97f4a7c15ull + 3 } };
    uint32_t frames = 2 + rules_below(&a.r, 3);
    world_table_t tab;
    world_want_t w;
    bool ok;

    a.swap = t->flag && !strcmp(t->flag, "swap");
    world_start(&tab, tab.text[2]);
    snprintf(tab.text[2], WORLD_TEXT, "game:log%u-%u@0.%u.0", rules_below(&a.r,
        100), rules_below(&a.r, 100), rules_below(&a.r, 10));
    world_make_log(&tab, &a.r);
    world_want_log(&tab, &w);
    ok = load_log(&a, &tab);
    world_forget();
    if (ok)
        host_run_frames_unsaid(a.h.w, (int)frames);
    ok = ok && check_lines(&a, &w, tab.identity, frames);
    if (a.h.w)
        (void)bridge_destroy(a.h.w);
    return (ok);
}
