/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "switcher.h"

static uint32_t count_rows(uint32_t q)
{
    uint32_t rows = 0;

    for (uint32_t s = 0; s < bridge_get_span_count(q); s++)
        rows += bridge_get_rows(bridge_get_span(q, s));
    return (rows);
}

BRIDGE_EXPORT(make) int make(void)
{
    switch_t v = { (int32_t)++switch_frame };
    uint64_t id;

    if (switch_frame == 1 || switch_frame == 2) {
        id = bridge_spawn();
        BRIDGE_ATTACH(id, switch_mark, v);
    }
#ifdef SWITCH_TWO
    if (switch_frame == 2)
        BRIDGE_ATTACH(bridge_spawn(), switch_mark, v);
#endif
    return (0);
}

BRIDGE_EXPORT(push) int push(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "push", switch_frame,
        count_rows(switch_push_q));
    return (0);
}

BRIDGE_EXPORT(watch) int watch(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "watch", switch_frame,
        bridge_get_span_count(switch_watch_q));
    return (0);
}

BRIDGE_EXPORT(hear) int hear(void)
{
#ifdef SWITCH_NEW
    BRIDGE_LOG(BRIDGE_LOG_INFO, "hear", switch_frame,
        count_rows(switch_hear_q));
#else
    BRIDGE_LOG(BRIDGE_LOG_INFO, "hear", switch_frame,
        bridge_get_trigger_count(switch_hear_q));
#endif
    return (0);
}

#ifdef SWITCH_NEW
BRIDGE_EXPORT(shove) int shove(void)
{
    return (push());
}
#endif
