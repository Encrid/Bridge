/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"
#include "reach.h"

/* g <count> <stem> <kept> <gives> */
void planned_set_seek(const test_api_t *api, planned_line_t *l)
{
    const char *stem;
    uint32_t len;

    planned.sought = planned_read_number(l);
    len = planned_read_word(l, &stem);
    planned.stem_len = len < sizeof(planned.stem) ? len
        : (uint32_t)sizeof(planned.stem);
    memcpy(planned.stem, stem, planned.stem_len);
    planned.kept_at = planned_read_number(l) ? api->alloc(api, 40) : 0;
    planned.gives = planned_read_number(l);
}

/*
** Says "kept" with a type and its value in the first row that sa walks, by the
** slot in the persistent memory, plus 1. False if it holds no slot yet.
*/
static bool read_kept(const test_api_t *api, uint32_t i)
{
    const bridge_query_t *q = test_get_query(api, planned.systems[0]);
    const uint32_t *span = test_get_span(api, q, 0, 1);
    uint32_t slot = 0;
    uint32_t base;
    uint32_t value = 0;

    if (planned.kept_at)
        memcpy(&slot, api->shared_base + planned.kept_at + 4ull * i, 4);
    if (!slot)
        return (false);
    base = q->spans ? get_column_bases(api)[span[0]
        * test_get_header(api)->types + slot - 1] : 0;
    if (base)
        memcpy(&value, api->shared_base + base + 4ull * span[1], 4);
    planned_say(api, "kept", i, value);
    return (true);
}

/* Finds each type of the letter g, and says "found" with the slots given. */
void planned_seek(const test_api_t *api)
{
    char name[sizeof(planned.stem) + 1];
    uint32_t given = 0;
    uint32_t slot;

    memcpy(name, planned.stem, planned.stem_len);
    for (uint32_t i = 0; i < planned.sought; i++) {
        name[planned.stem_len] = (char)('0' + i % 10);
        slot = read_kept(api, i) ? 0 : api->find(api, TEST_STATE(api,
            bridge_lookup_t, test_put(api, name, planned.stem_len + 1),
            planned.stem_len + 1, UINT32_MAX, 0, 0));
        given += slot != BRIDGE_NO_SLOT;
        slot++;
        if (planned.kept_at && slot > 1)
            memcpy(api->shared_base + planned.kept_at + 4ull * i, &slot, 4);
    }
    if (planned.sought)
        planned_say(api, "found", given, 0);
}
