/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_OFFSETS_SPAN_H
    #define TEST_OFFSETS_SPAN_H

    #include "test_offsets_acc.h"

/* Where a query slot is. One that is not before the observer slots traps. */
static inline uint32_t bridge_get_query(uint32_t query)
{
    const uint64_t at = BRIDGE_HEADER(queries) + (uint64_t)query
        * sizeof(bridge_query_t);

    if (at + sizeof(bridge_query_t) > BRIDGE_HEADER(observers))
        acc_trap();
    return ((uint32_t)at);
}

static inline uint32_t bridge_get_span_count(uint32_t query)
{
    return (acc_get_own_32(bridge_get_query(query)));
}

static inline uint32_t bridge_get_span(uint32_t query, uint32_t i)
{
    return (acc_get_own_32(bridge_get_query(query) + 4u) + i * BRIDGE_SPAN_SIZE);
}

static inline uint64_t bridge_get_listed(uint32_t query, uint32_t i)
{
    return (acc_get_own_64(acc_get_own_32(bridge_get_query(query) + 4u)
        + i * 8u));
}

static inline uint32_t bridge_get_span_table(uint32_t span)
{
    return (acc_get_own_32(span));
}

static inline uint32_t bridge_get_rows(uint32_t span)
{
    return (acc_get_rows(bridge_get_span_table(span)));
}

#endif
