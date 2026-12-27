/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#define INPUTS_OWN
#include "rules_inputs.h"

/* The first byte of a value: the size of its type is not known here. */
int inputs_write(bridge_world_t *w, const char *identity,
    const bridge_edit_t *edits, uint32_t count)
{
    int got;

    inputs_note_text(identity);
    for (uint32_t i = 0; edits && i < count && i < 1024; i++) {
        inputs_note(&edits[i], offsetof(bridge_edit_t, value));
        if (edits[i].kind == BRIDGE_EDIT_ATTACH)
            inputs_note(edits[i].value, 1);
    }
    got = bridge_write(w, identity, edits, count);
    if (!got)
        inputs_judge_tick(w);
    return (got);
}

int inputs_unload(bridge_world_t *w, const char *identity)
{
    int got;

    inputs_note_text(identity);
    inputs_drop(w);
    inputs_drop_first(w);
    got = bridge_unload(w, identity);
    if (!got)
        inputs_judge_tick(w);
    return (got);
}

int inputs_spawn(bridge_world_t *w, const char *identity, uint64_t *ids,
    uint32_t count)
{
    inputs_note(&count, sizeof(count));
    return (bridge_spawn(w, identity, ids, count));
}

int inputs_spawn_at(bridge_world_t *w, const uint64_t *ids, uint32_t count)
{
    inputs_note(&count, sizeof(count));
    if (count <= 1024)
        inputs_note(ids, 8ull * count);
    return (bridge_spawn_at(w, ids, count));
}

int inputs_spawn_in(bridge_world_t *w, uint32_t range, uint64_t *ids,
    uint32_t count)
{
    inputs_note(&range, sizeof(range));
    inputs_note(&count, sizeof(count));
    return (bridge_spawn_in(w, range, ids, count));
}
