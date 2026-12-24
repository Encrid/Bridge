/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "nested.h"
#include "offsets_idle.h"

static uint32_t body;
static uint32_t reading;

BRIDGE_EXPORT(read) int read(void)
{
    uint32_t span = bridge_get_span(reading, 0);
    uint32_t table = bridge_get_span_table(span);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "body",
        (uint32_t)BRIDGE_GET(body_t, at.y, body, table, 0),
        (uint32_t)BRIDGE_GET(body_t, team, body, table, 0));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "more",
        (uint32_t)BRIDGE_GET(body_t, flags, body, table, 0),
        (uint32_t)BRIDGE_GET(body_t, mass, body, table, 0));
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t terms[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};
    body_t b = {{ 1.0f, 2.0f }, BLUE, SOLID | HIDDEN, 4.0f };

#ifndef LEAVE_OUT_VEC2
    BRIDGE_DECLARE(BRIDGE_STRUCT, "game:vec2_t", vec2_t, BRIDGE_STRIP,
        BRIDGE_TABLE);
#endif
#ifndef LEAVE_OUT_TEAM
    BRIDGE_DECLARE(BRIDGE_ENUM, "game:team_t", team_t, BRIDGE_STRIP,
        BRIDGE_TABLE);
#endif
#ifndef LEAVE_OUT_FLAGS
    BRIDGE_DECLARE(BRIDGE_BITMASK, "game:flags_t", flags_t, BRIDGE_STRIP,
        BRIDGE_TABLE);
#endif
    body = BRIDGE_COMPONENT("game:Body", body_t, BRIDGE_DELETE, BRIDGE_TABLE);
#ifdef SQUAD
    (void)BRIDGE_COMPONENT("game:Squad", squad_t, BRIDGE_DELETE, BRIDGE_TABLE);
    (void)BRIDGE_COMPONENT("game:Crew", crew_t, BRIDGE_DELETE, BRIDGE_TABLE);
#endif
    terms[0].slot = body;
    reading = BRIDGE_ADD_SYSTEM("read", "update", terms, 1, nullptr, 0,
        nullptr, 0);
    BRIDGE_ATTACH(bridge_spawn(), body, b);
    return (0);
}
