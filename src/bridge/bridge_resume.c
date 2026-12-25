/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "bridge_inside.h"
#include "say.h"

static bool stop_on_other(bridge_world_t *w, const module_t *m)
{
    const module_t *n = w->modules;

    w->stopped_by = nullptr;
    w->stopped_stem = nullptr;
    while (n && (n == m || !n->stopped || n->on_error != BRIDGE_FAIL))
        n = n->next;
    if (n)
        bridge_stop(w, n->identity, "was stopped");
    return (n != nullptr);
}

void bridge_resume(bridge_world_t *w, const module_t *m)
{
    say_t about = { m, nullptr, BRIDGE_NOTICE };

    if (!w->stopped_stem || stop_on_other(w, m))
        return;
    say_about(w, &about, "the world runs again: module '%s' is back",
        m->identity);
}

void bridge_give_up(bridge_world_t *w, const module_t *m)
{
    say_t about = { m, nullptr, BRIDGE_NOTICE };
    bool kept = BRIDGE_CUT(give_up);

    if ((!w->stopped_stem | kept) || stop_on_other(w, m))
        return;
    say_about(w, &about, "the world runs again: module '%s' is unloaded, "
        "and it goes on without it", m->identity);
}
