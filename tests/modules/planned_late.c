/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/*
** h <when> <entry> <words>: 1 call of alloc for that many words of 8 bytes, 0,
** or of find for the type pa:Pos, 1. The system sa makes it at each
** run, when is 0, or shutdown does.
*/
void planned_set_late([[maybe_unused]] const test_api_t *api,
    planned_line_t *l)
{
    planned.late_when = planned_read_number(l) + 1;
    planned.late_entry = planned_read_number(l);
    planned.late_words = planned_read_number(l);
}

/*
** Says "kept" with how many of the bytes that alloc gave are zero, after which
** none is, or "slot" with what find gave. A refused call gives 0, and it says
** nothing.
*/
void planned_call_late(const test_api_t *api, uint32_t when)
{
    const uint32_t len = 8 * planned.late_words;
    uint32_t zeros = 0;
    uint32_t at;

    if (planned.late_when != when + 1)
        return;
    if (planned.late_entry) {
        at = test_put(api, "pa:Pos", 6);
        at = api->find(api, TEST_STATE(api, bridge_lookup_t, at, 6,
            UINT32_MAX, 0, 0));
        if (at)
            planned_say(api, "slot", at, 0);
        return;
    }
    at = api->alloc(api, len);
    if (!at)
        return;
    for (uint32_t i = 0; i < len; i++)
        zeros += !api->shared_base[at + i];
    memset(api->shared_base + at, 1, len);
    planned_say(api, "kept", zeros, at % 8);
}
