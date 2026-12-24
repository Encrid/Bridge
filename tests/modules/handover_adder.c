/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "handover.h"

static uint32_t num;
static uint32_t query;

/* Adds 1 to the value of each entity, in each table. */
BRIDGE_EXPORT(add) int add(void)
{
    uint32_t table;

    for (uint32_t i = 0; i < bridge_get_span_count(query); i++) {
        table = bridge_get_span_table(bridge_get_span(query, i));
        for (uint32_t row = 0; row < acc_get_rows(table); row++)
            BRIDGE_SET(num_t, n, num, table, row,
                BRIDGE_GET(num_t, n, num, table, row) + 1);
    }
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t term = { 0, BRIDGE_WRITE, BRIDGE_AND, 0 };

    num = BRIDGE_COMPONENT("handover:Num", num_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    term.slot = num;
    query = BRIDGE_ADD_SYSTEM("add", "update", &term, 1, nullptr, 0,
        nullptr, 0);
    return (0);
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (init());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
