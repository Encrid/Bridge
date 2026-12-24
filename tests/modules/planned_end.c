/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/* How a call of the module ends: tests/rules/rules_lives.c. */
enum planned_ends : uint32_t { ENDS_WELL, ENDS_STATUS, ENDS_REFUSED,
    ENDS_BOTH };

/*
** z <token> <first> <last> <index> <generation>: the module says "began"
** with its token, and an entity of it gets a reference, of the first type,
** to a new one. The first call ends as first says, and shutdown as last
** says. Shutdown says "ended" with the token and the count of the entities
** that hold the reference, and destroys the entity of index and generation.
*/
void planned_set_ends(const test_api_t *api, planned_line_t *l)
{
    uint64_t from;

    planned.token = planned_read_number(l);
    planned.first = planned_read_number(l);
    planned.last = planned_read_number(l);
    planned.doomed = planned_read_number(l);
    planned.doomed |= (uint64_t)planned_read_number(l) << 32;
    planned_say(api, "began", planned.token, 0);
    planned.target = api->spawn(api);
    from = api->spawn(api);
    api->attach(api, from, planned.types[0], test_put(api, &planned.target,
        sizeof(planned.target)));
}

void planned_tell_end(const test_api_t *api)
{
    const bridge_holders_t h = { sizeof(h), planned.types[0],
        planned.target, 0, 0 };
    bridge_holders_t asks = h;

    if (!planned.token)
        return;
    asks.out = test_put(api, &h, 8);
    planned_say(api, "ended", planned.token, api->holders(api, test_put(api,
        &asks, sizeof(asks))));
    api->destroy(api, planned.doomed);
}

int planned_end(const test_api_t *api, uint32_t how)
{
    if (how == ENDS_REFUSED || how == ENDS_BOTH)
        api->destroy(api, 0);
    return (how == ENDS_STATUS || how == ENDS_BOTH ? 5 : 0);
}
