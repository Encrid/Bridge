/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "copier.h"

static uint64_t get_ref(enum copier_name at, uint32_t field)
{
    uint64_t e = bridge_get_location(copier_ids[at]);
    uint32_t table = bridge_get_entity_table(e);

    if (!bridge_is_alive(copier_ids[at])
        || !bridge_has_column(copier_slot[WHEEL], table))
        return (UINT64_MAX);
    return (acc_get_64(copier_slot[WHEEL], table, bridge_get_entity_row(e),
        field));
}

static void say_copy(uint32_t table, uint32_t row)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "c body spark",
        acc_get_32(copier_slot[BODY], table, row, 0),
        acc_is_on(copier_slot[SPARK], table, row));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "c gpu prefab",
        (uint32_t)bridge_has_column(copier_slot[GPU], table),
        (uint32_t)bridge_has_column(copier_slot[PREFAB], table));
}

static void say_group(void)
{
    uint32_t out = bridge_take_scratch(16);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "c1 body peer",
        get_ref(C1, 0) == copier_ids[C], get_ref(C1, 8) == copier_ids[C2]);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "c2 body peer",
        get_ref(C2, 0) == copier_ids[C], get_ref(C2, 8) == copier_ids[X]);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "cd cs alive",
        (uint32_t)bridge_is_alive(copier_ids[CD]) * 10
        + bridge_get_entity_table(bridge_get_location(copier_ids[CD])),
        (uint32_t)bridge_is_alive(copier_ids[CS]) * 10
        + bridge_get_entity_table(bridge_get_location(copier_ids[CS])));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "cc cx alive",
        (uint32_t)bridge_is_alive(copier_ids[CC]) * 10
        + bridge_get_entity_table(bridge_get_location(copier_ids[CC])),
        (uint32_t)bridge_is_alive(copier_ids[CX]));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "cf alive table",
        (uint32_t)bridge_is_alive(copier_ids[CF]),
        bridge_get_entity_table(bridge_get_location(copier_ids[CF])));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "c holders", copier_frame,
        bridge_holders(BRIDGE_STATE(bridge_holders_t, copier_slot[WHEEL],
        copier_ids[C], out, 16)));
}

BRIDGE_EXPORT(look) int look(void)
{
    uint32_t span;
    uint32_t table;

    for (uint32_t s = 0; s < bridge_get_span_count(copier_query[1]); s++) {
        span = bridge_get_span(copier_query[1], s);
        table = bridge_get_span_table(span);
        for (uint32_t r = 0; r < bridge_get_rows(span); r++)
            if (bridge_get_entity(table, r) == copier_ids[C])
                say_copy(table, r);
    }
    return (0);
}

BRIDGE_EXPORT(group) int group(void)
{
    if (copier_frame == 2)
        say_group();
    if (copier_frame == 3)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "c1 c2 alive",
            (uint32_t)bridge_is_alive(copier_ids[C1]),
            (uint32_t)bridge_is_alive(copier_ids[C2]));
    return (0);
}

BRIDGE_EXPORT(kept) int kept(void)
{
    uint32_t at = (uint32_t)copier_ids[C];

    if (bridge_has(copier_slot[DUST], copier_ids[C]))
        BRIDGE_LOG(BRIDGE_LOG_INFO, "c dust", copier_frame,
            acc_get_32(copier_slot[DUST], at, 0, 0));
    if (bridge_has(copier_slot[FLAG], copier_ids[C]))
        BRIDGE_LOG(BRIDGE_LOG_INFO, "c flag", copier_frame,
            acc_get_32(copier_slot[FLAG], at, 0, 0));
    return (0);
}

BRIDGE_EXPORT(heard) int heard(void)
{
    uint32_t t;

    for (uint32_t i = 0; i < bridge_get_trigger_count(0); i++) {
        t = bridge_get_trigger(0, i);
        if (bridge_get_trigger_id(t) == copier_ids[C])
            BRIDGE_LOG(BRIDGE_LOG_INFO, "c heard", copier_frame,
                bridge_get_trigger_events(t));
    }
    return (0);
}

BRIDGE_EXPORT(steal) int steal(void)
{
    uint32_t span = bridge_get_span(copier_query[1], 0);
    uint64_t got;

    if (!bridge_get_span_count(copier_query[1]) || !bridge_get_rows(span))
        return (0);
    got = bridge_get_entity(bridge_get_span_table(span), 0);
    (void)copier_clone(&got, 1, &got);
    return (0);
}
