/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rules_area_world.h"

static const rules_entry_t WORLD_RULES[] = {
    { "settings", rules_settings },
    { "log", rules_log },
    { "create", rules_create },
    { "slices", rules_slices }
};

uint32_t rules_area_world(const rules_entry_t **rules)
{
    *rules = WORLD_RULES;
    return ((uint32_t)(sizeof(WORLD_RULES) / sizeof(*WORLD_RULES)));
}

bool world_fail(rules_try_t *t, const char *format, ...)
{
    va_list args;

    if (t->why[0])
        return (false);
    va_start(args, format);
    vsnprintf(t->why, sizeof(t->why), format, args);
    va_end(args);
    return (false);
}

void world_set_host(host_t *h)
{
    host_init(h, 0, nullptr);
    h->cfg.backend_count = 1;
    h->sink = world_hear;
    world_forget();
}

uint32_t world_find_type(bridge_world_t *w, const char *name)
{
    alignas(8) uint8_t room[512];
    const bridge_description_t *d = (const void *)room;
    int count = bridge_count_types(w);

    for (int i = 0; i < count; i++)
        if (bridge_describe(w, nullptr, (uint32_t)i, (bridge_buffer_t){
            room, sizeof(room) }) > 0 && strlen(name)
            == d->declaration.name_len && !memcmp(name, room
                + d->declaration.name, d->declaration.name_len))
            return ((uint32_t)i);
    return (UINT32_MAX);
}

bool world_alone(world_run_t *a, world_table_t *t, uint32_t kind,
    int64_t heap)
{
    host_t h;
    bridge_world_t *kept = a->h.w;
    bool ok;

    world_set_host(&h);
    h.cfg.budget.heap = heap;
    a->h.w = bridge_create(&h.cfg, h.sink, nullptr);
    ok = a->h.w ? world_try(a, t, kind) : world_fail(a->t, "%s: no world: "
        "%s", WORLD_KIND[kind], world_heard());
    if (a->h.w)
        (void)bridge_destroy(a->h.w);
    a->h.w = kept;
    return (ok);
}
