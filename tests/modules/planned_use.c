/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/*
** u <bytes> <elements> <nanos> <units> <rest>: the module grows its own memory
** and its reference tables, says "came" with its turn, and waits. It says "memory" or
** "elements" if it may not grow. The system sa does the units of work at each
** run. Shutdown says "left" with its turn, and waits the nanoseconds of rest. An amount of 0
** does nothing. The wait is last, since it can end the start.
*/
void planned_use(const test_api_t *api, planned_line_t *l)
{
    uint32_t nanos;

    if (!api->grow(api, planned_read_number(l)))
        planned_say(api, "memory", 0, 0);
    if (!api->grow_elements(api, planned_read_number(l)))
        planned_say(api, "elements", 0, 0);
    nanos = planned_read_number(l);
    planned.units = planned_read_number(l);
    planned.rest = planned_read_number(l);
    planned_say(api, "came", api->wait(api, 0), 0);
    api->wait(api, nanos);
}

/* Each slice of a system does the units, and each but the last 1 less. */
void planned_work(const test_api_t *api, bool sliced)
{
    const bridge_slice_t *s = (const bridge_slice_t *)((const uint8_t *)
        test_get_header(api) + BRIDGE_SLICE_AT);

    api->spend(api, planned.units - (sliced && planned.units
        && s->slice + 1 < s->slices));
}

void planned_rest(const test_api_t *api)
{
    if (!planned.rest)
        return;
    planned_say(api, "left", api->wait(api, 0), 0);
    api->wait(api, planned.rest);
}
