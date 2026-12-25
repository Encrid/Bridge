/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/* g <count> <stem> */
void planned_set_seek(const test_api_t *api, planned_line_t *l)
{
    const char *stem;
    uint32_t len;

    (void)api;
    planned.sought = planned_read_number(l);
    len = planned_read_word(l, &stem);
    planned.stem_len = len < sizeof(planned.stem) ? len
        : (uint32_t)sizeof(planned.stem);
    memcpy(planned.stem, stem, planned.stem_len);
}

/* Finds each type of the letter g, and says "found" with the slots given. */
void planned_seek(const test_api_t *api)
{
    char name[sizeof(planned.stem) + 1];
    uint32_t given = 0;

    memcpy(name, planned.stem, planned.stem_len);
    for (uint32_t i = 0; i < planned.sought; i++) {
        name[planned.stem_len] = (char)('0' + i % 10);
        given += api->find(api, TEST_STATE(api, bridge_lookup_t,
            test_put(api, name, planned.stem_len + 1), planned.stem_len + 1,
            UINT32_MAX, 0, 0)) != BRIDGE_NO_SLOT;
    }
    if (planned.sought)
        planned_say(api, "found", given, 0);
}
