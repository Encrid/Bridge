/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_plan.h"

constexpr uint32_t TRACE_DEEP = 8;

static thread_local bridge_trace_t open_runs[TRACE_DEEP];
static thread_local uint32_t deep;
thread_local uint32_t plan_ended;

/*
** The trace of each world of the module planned: docs/extern/bridge.h.md,
** *bridge_set_trace*. An end has the name and the flags of the last begin on
** its thread that is open, and only a barrier has a name with no colon. The
** part fails if a step is strange, or if TRACE_DEEP begins have no end.
*/
void plan_trace(void *ud, const bridge_trace_t *t)
{
    const bool colon = memchr(t->name, ':', t->name_len) != nullptr;
    bool strange = !ud || colon == (t->barrier != 0) || t->pad;

    if (t->step == BRIDGE_TRACE_BEGIN) {
        strange = strange || deep == TRACE_DEEP;
        if (deep < TRACE_DEEP)
            open_runs[deep++] = *t;
    } else {
        deep -= deep != 0;
        plan_ended += t->barrier != 0;
        strange = strange || open_runs[deep].name != t->name
            || open_runs[deep].observer != t->observer
            || open_runs[deep].barrier != t->barrier;
    }
    if (strange)
        plan_heard.strange++;
}
