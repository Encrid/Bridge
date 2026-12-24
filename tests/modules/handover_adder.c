/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "handover.h"

static uint32_t num;
static uint32_t query;
static uint32_t word;
static uint32_t hears;
static uint32_t frame;

/* Adds 1 to the value of each entity, in each table. Then sends a message. */
BRIDGE_EXPORT(add) int add(void)
{
    uint32_t table;

    for (uint32_t i = 0; i < bridge_get_span_count(query); i++) {
        table = bridge_get_span_table(bridge_get_span(query, i));
        for (uint32_t row = 0; row < acc_get_rows(table); row++)
            BRIDGE_SET(num_t, n, num, table, row,
                BRIDGE_GET(num_t, n, num, table, row) + 1);
    }
    frame++;
    HANDOVER_SEND(word, 0, frame);
    return (0);
}

/* Says each message that it hears. */
BRIDGE_EXPORT(hear) int hear(void)
{
    const uint32_t at = bridge_get_trigger(hears, 0);

    for (uint32_t i = 0; i < bridge_get_trigger_count(hears); i++)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "word", acc_get_own_32(at + 8 * i),
            acc_get_own_32(at + 8 * i + 4));
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t term = { 0, BRIDGE_WRITE, BRIDGE_AND, 0 };

    num = BRIDGE_COMPONENT("handover:Num", num_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    word = BRIDGE_COMPONENT("handover:Word", word_t, BRIDGE_DELETE,
        BRIDGE_MESSAGE);
    term.slot = num;
    query = BRIDGE_ADD_SYSTEM("add", "update", &term, 1, &word, 1, nullptr,
        0);
    term = (bridge_term_t){ word, BRIDGE_READ, BRIDGE_AND, 0 };
    hears = BRIDGE_OBSERVER("hear", BRIDGE_ON_MESSAGE, &term, 1, nullptr, 0,
        nullptr, 0);
    frame = 0;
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
