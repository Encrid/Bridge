/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "ents.h"

static void say_changed(uint32_t q)
{
    uint32_t rows = 0;

    for (uint32_t s = 0; s < bridge_get_span_count(q); s++)
        rows += bridge_get_rows(bridge_get_span(q, s));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "changed", ents_frame, rows);
}

BRIDGE_EXPORT(links) int links(void)
{
    say_changed(ents_query[0]);
    return (0);
}

BRIDGE_EXPORT(bodies) int bodies(void)
{
    say_changed(ents_query[1]);
    return (0);
}

BRIDGE_EXPORT(heard) int heard(void)
{
    for (uint32_t i = 0; i < bridge_get_trigger_count(0); i++)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "link heard", ents_frame,
            bridge_get_trigger_events(bridge_get_trigger(0, i)));
    return (0);
}
