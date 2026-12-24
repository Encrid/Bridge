/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "aimer.h"

static uint32_t get_count(uint32_t table)
{
    uint32_t base = acc_get_own_32(BRIDGE_HEADER(column_base)
        + 4u * (table * BRIDGE_HEADER(types) + aimer_slot[LIT]));

    return (acc_get_shared_32(base - 12u));
}

/* Says how many toggles the tables count as on, and how many bits are on. */
BRIDGE_EXPORT(look) int look(void)
{
    uint32_t count = 0;
    uint32_t on = 0;
    uint32_t table;

    for (uint32_t s = 0; s < bridge_get_span_count(aimer_queries[2]); s++) {
        table = bridge_get_span_table(bridge_get_span(aimer_queries[2], s));
        count += get_count(table);
        for (uint32_t r = 0; r < acc_get_rows(table); r++)
            on += (uint32_t)bridge_is_on(aimer_slot[LIT], table, r);
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "look", count, on);
    return (0);
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (0);
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
