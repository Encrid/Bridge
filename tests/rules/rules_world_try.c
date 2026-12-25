/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_area_world.h"
#include "rules_plan.h"

static bool check_path(world_run_t *a, const world_table_t *t, uint32_t type)
{
    const void *items = nullptr;
    bridge_list_ref_t ref = { 0, type, WORLD_KEY[WORLD_PATH].at };
    int64_t len = bridge_read_list(a->h.w, ref, &items, nullptr);
    int64_t want = t->set[WORLD_PATH] ? (int64_t)strlen(t->text[1]) : 0;

    if (len <= 0 && !want)
        return (true);
    if (len != want || memcmp(items, t->text[1], (size_t)want))
        return (world_fail(a->t, "%s: the field 'path' holds %lld bytes, "
            "and its setting %lld", WORLD_KIND[t->kind], (long long)len,
            (long long)want));
    return (true);
}

static bool check_row(world_run_t *a, const world_table_t *t, uint32_t type)
{
    static const uint8_t zero[8] = {};
    world_settings_t v = {};
    const uint8_t *row = (const uint8_t *)&v;
    char title[16] = {};
    uint32_t k = 0;

    if (bridge_read_value(a->h.w, 0, type, (bridge_buffer_t){ &v,
        sizeof(v) }) != 1)
        return (world_fail(a->t, "%s: the settings were not given",
            WORLD_KIND[t->kind]));
    while (k < WORLD_KEYS && (k == WORLD_TITLE || k == WORLD_PATH
        || !memcmp(row + WORLD_KEY[k].at, t->set[k] ? t->want[k] : zero,
            WORLD_KEY[k].size)))
        k++;
    if (k < WORLD_KEYS)
        return (world_fail(a->t, "%s: the field '%s' holds another value",
            WORLD_KIND[t->kind], WORLD_KEY[k].name));
    if (t->set[WORLD_TITLE])
        memcpy(title, t->text[0], strlen(t->text[0]));
    if (memcmp(v.title, title, sizeof(title)))
        return (world_fail(a->t, "%s: the field 'title' holds another text",
            WORLD_KIND[t->kind]));
    return (check_path(a, t, type));
}

static bool judge_refused(world_run_t *a, const world_table_t *t, int got,
    int before)
{
    const char *kind = WORLD_KIND[t->kind];

    if (!got)
        return (world_fail(a->t, "%s: a load that must be refused loaded",
            kind));
    if (!strstr(world_heard(), t->why))
        return (world_fail(a->t, "%s: refused, and not with '%s': %s", kind,
            t->why, world_heard()));
    if (bridge_list_modules(a->h.w, nullptr, 0) != before)
        return (world_fail(a->t, "%s: a refused load changed the modules",
            kind));
    return (true);
}

static bool judge_loaded(world_run_t *a, const world_table_t *t)
{
    uint32_t type = plan_find_type(a->h.w, "game:Settings");
    bool none = t->config && !strcmp(t->config, BRIDGE_NO_CONFIG);
    bool ok = true;

    if (none && bridge_read_value(a->h.w, 0, type, (bridge_buffer_t){})
        == 1)
        ok = world_fail(a->t, "%s: the config is none, and the settings were "
            "given", WORLD_KIND[t->kind]);
    if (!none)
        ok = check_row(a, t, type);
    if (bridge_unload(a->h.w, t->identity))
        return (world_fail(a->t, "%s: the unload was refused: %s",
            WORLD_KIND[t->kind], world_heard()));
    return (ok);
}

bool world_try(world_run_t *a, world_table_t *t, uint32_t kind)
{
    bridge_artifact_t art;
    int before = bridge_list_modules(a->h.w, nullptr, 0);
    bool refuse = (t->why[0] != '\0') != a->swap;
    int got;

    host_state_guarded(&art, t->identity, t->file);
    art.cfg.spawns = 32;
    art.cfg.persistent = 64;
    art.cfg.config = t->config;
    art.cfg.settings = t->s;
    art.cfg.setting_count = t->count;
    t->kind = kind;
    a->reached[kind]++;
    world_forget();
    got = bridge_load(a->h.w, &art);
    if (refuse)
        return (judge_refused(a, t, got, before));
    if (got)
        return (world_fail(a->t, "%s: a load that must load was refused: %s",
            WORLD_KIND[kind], world_heard()));
    return (judge_loaded(a, t));
}
