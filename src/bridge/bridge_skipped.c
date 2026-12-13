/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_inside.h"
#include "say.h"

int bridge_say_skipped(bridge_world_t *w, module_t *m)
{
    uint32_t skipped = m->skipped;

    m->skipped = 0;
    if (!skipped)
        return (0);
    say_about(w, &(say_t){ m, nullptr, BRIDGE_WARN }, "module '%s' changes "
        "nothing with %u of its edits: their entity is dead, or a husk that "
        "they cannot change", m->identity, skipped);
    return (BRIDGE_WRITE_SKIPPED);
}
