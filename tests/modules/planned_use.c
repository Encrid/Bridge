/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/*
** u <bytes> <elements> <nanos> <units>: the module grows its own memory and its
** reference tables, and waits. It says "memory" or "elements" if it may not
** grow. The system sa does the units of work at each run. An amount of 0 does
** nothing. The wait is last, since it can end the start.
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
    api->wait(api, nanos);
}
