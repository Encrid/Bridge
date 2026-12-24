/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#define INPUTS_OWN
#include "rules_inputs.h"

int inputs_run_phase(bridge_world_t *w, const char *phase)
{
    inputs_note_text(phase);
    return (bridge_run_phase(w, phase));
}

int inputs_order(bridge_world_t *w, const bridge_order_t *pairs,
    uint32_t count)
{
    inputs_note(&count, sizeof(count));
    for (uint32_t i = 0; pairs && i < count && i < 64; i++) {
        inputs_note_text(pairs[i].before);
        inputs_note_text(pairs[i].after);
    }
    return (bridge_set_order(w, pairs, count));
}
