/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_OFFSETS_OBSERVER_H
    #define TEST_OFFSETS_OBSERVER_H

    #include "test_offsets_acc.h"

/* Where an observer slot is. One that is not before the columns traps. */
static inline uint32_t bridge_get_observer(uint32_t observer)
{
    const uint64_t at = BRIDGE_HEADER(observers) + (uint64_t)observer
        * sizeof(bridge_list_t);

    if (at + sizeof(bridge_list_t) > BRIDGE_HEADER(column_base))
        acc_trap();
    return ((uint32_t)at);
}

static inline uint32_t bridge_get_trigger_count(uint32_t observer)
{
    return (acc_get_own_32(bridge_get_observer(observer)));
}

static inline uint32_t bridge_get_trigger(uint32_t observer, uint32_t i)
{
    return (acc_get_own_32(bridge_get_observer(observer) + 4u)
        + i * (uint32_t)sizeof(bridge_trigger_t));
}

static inline uint64_t bridge_get_trigger_id(uint32_t trigger)
{
    return (acc_get_own_64(trigger));
}

static inline uint32_t bridge_get_trigger_events(uint32_t trigger)
{
    return (acc_get_own_32(trigger + 8u));
}

#endif
