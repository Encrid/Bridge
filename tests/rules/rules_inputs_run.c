/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#define INPUTS_OWN
#include "rules_kept.h"
#include "rules_inputs_copy.h"

inputs_still_t inputs_still;

/* With the flag lies, a call that allocates counts as 1 of the phase. */
static int run_still(bridge_world_t *w, const char *phase)
{
    int got;

    kept_refuse_all();
    if (inputs_still.lies)
        (void)bridge_set_order(w, nullptr, 0);
    got = bridge_run_phase(w, phase);
    inputs_still.taken += kept_is_refused();
    kept_refuse("malloc", 0);
    inputs_still.phases++;
    return (got);
}

int inputs_run_phase(bridge_world_t *w, const char *phase)
{
    inputs_note_text(phase);
    return (inputs_still.on ? run_still(w, phase)
        : bridge_run_phase(w, phase));
}

void inputs_run_frames(bridge_world_t *w, int count)
{
    for (int i = 0; i < count; i++) {
        (void)inputs_run_phase(w, "update");
        (void)inputs_run_phase(w, "present");
    }
}

int inputs_order(bridge_world_t *w, const bridge_order_t *pairs,
    uint32_t count)
{
    inputs_block_t *copies = nullptr;
    int got;

    inputs_note(&count, sizeof(count));
    for (uint32_t i = 0; pairs && i < count && i < 64; i++) {
        inputs_note_text(pairs[i].before);
        inputs_note_text(pairs[i].after);
    }
    got = bridge_set_order(w, inputs_copy_order(&copies, pairs, count),
        count);
    inputs_spoil(&copies);
    return (got);
}
