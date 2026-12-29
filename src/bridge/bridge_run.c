/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_cut.h"
#include "bridge_inside.h"
#include "say.h"

static int take_end(bridge_world_t *w)
{
    bool asked = w->end_asked;

    if (w->again_asked) {
        w->again_asked = false;
        return (3);
    }
    w->end_asked = false;
    return (asked ? 2 : 0);
}

int bridge_run_phase_now(bridge_world_t *w, const char *name)
{
    uint32_t phase;

    if (bridge_check_call(w, nullptr))
        return (1);
    phase = w->phase_count;
    if (name)
        phase = bridge_find_phase(w->phases, w->phase_count, name,
            strlen(name));
    if (phase == w->phase_count) {
        say_error(w, "phase '%s' is not one the deployment declared",
            name ? name : "");
        return (1);
    }
    if (BRIDGE_CUT(phase_takes))
        free(malloc(1));
    schedule_run(w, phase);
    block_barrier(w);
    return (take_end(w));
}

int bridge_list_modules_now(bridge_world_t *w, bridge_module_info_t *out,
    int max)
{
    const module_t *m = w->modules;
    bool running = BRIDGE_CUT(list_running);
    bool stopped = BRIDGE_CUT(list_stopped);
    int count = 0;

    while (m) {
        if (out && count < max) {
            out[count].identity = m->identity;
            out[count].state = ((m->stopped & !stopped) | running)
                ? BRIDGE_STOPPED : BRIDGE_RUNNING;
            out[count].split = m->split;
        }
        count++;
        m = m->next;
    }
    return (count);
}
