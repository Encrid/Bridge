/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#define INPUTS_OWN
#include "cut.h"
#include "rules_kept.h"
#include "rules_inputs_copy.h"

static uint32_t phases;

/*
** Bridge takes no memory and no thread in a phase or at its barriers:
** docs/extern/bridge.h.md, *Out of memory*. The test build counts the calls.
*/
int inputs_run_phase(bridge_world_t *w, const char *phase)
{
    int got;

    inputs_note_text(phase);
    phases++;
    inputs_keep_first(w, phase);
    inputs_keep(w);
    cut_close(true);
    got = bridge_run_phase(w, phase);
    cut_close(false);
    inputs_keep_end(w, got);
    inputs_judge(w);
    if (!got)
        inputs_judge_tick(w);
    inputs_go_back(w, !got);
    return (got);
}

/* The phases that ran since the last call. */
uint32_t inputs_take_phases(void)
{
    const uint32_t ran = phases;

    phases = 0;
    return (ran);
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
    if (!got)
        inputs_tell_order(w, pairs, count);
    inputs_spoil(&copies);
    return (got);
}
