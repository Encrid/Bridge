/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "say.h"

static void flush_systems(bridge_world_t *w, const module_t *m)
{
    bridge_system_t *s;
    say_held_t held = {};

    for (uint32_t i = 0; i < w->system_count; i++) {
        s = w->systems[i];
        if (s->m != m)
            continue;
        held = (say_held_t){ { m, s, BRIDGE_ERR }, &s->gap, 0, 0 };
        say_flushed(w, &held, "%s '%s' failed",
            s->observer ? "observer" : "system", s->name);
    }
}

static void flush_budget(bridge_world_t *w, module_t *m)
{
    const char *what[5] = { "tables", "columns", "references", "heap",
        "messages" };
    const char *unit[5] = { "", " bytes", "", " bytes", " bytes" };
    uint32_t most[5] = { w->tables, w->columns_len, w->references,
        w->heap_len, w->messages_len };
    say_held_t held = { { m, nullptr, BRIDGE_ERR }, nullptr, 0, 0 };

    for (uint32_t i = 0; i < 5; i++) {
        held.gap = &m->gaps[i];
        say_flushed(w, &held, "module '%s': [budget] %s of %u%s is used "
            "up. Not applied, of the changes it asked", m->identity,
            what[i], most[i], unit[i]);
    }
}

void say_flush_module(bridge_world_t *w, module_t *m)
{
    say_held_t held = { { m, nullptr, BRIDGE_ERR }, nullptr, 0, 0 };

    flush_systems(w, m);
    flush_budget(w, m);
    held.gap = &m->gaps[5];
    say_flushed(w, &held, "module '%s' asked to destroy entities that "
        "carry nothing it may write. Left as they were", m->identity);
    held.gap = &m->gaps[6];
    say_flushed(w, &held, "module '%s' asked to attach or detach a "
        "component of an id that spawn never handed it. Left undone",
        m->identity);
    held = (say_held_t){ { m, nullptr, BRIDGE_WARN }, &m->gaps[7], 0, 0 };
    say_flushed(w, &held, "module '%s' changes nothing with more of its "
        "edits, whose entity is dead or a husk that they cannot change",
        m->identity);
}
