/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "aimer.h"

uint32_t aimer_ended;

static uint32_t moved;

/*
** end walks the links in the phase present, and is exclusive. For each of
** them it writes the toggle of the target, then destroys the walked entity.
*/
void aimer_add_end(void)
{
    bridge_term_t move[2];
    const uint32_t changes[TYPES] = { aimer_slot[LINK], aimer_slot[LIT],
        aimer_slot[NEAR], aimer_slot[PAD] };
    bridge_term_t end[2];

    move[0] = (bridge_term_t){ aimer_slot[PAD], BRIDGE_WRITE, BRIDGE_AND, 0 };
    move[1] = (bridge_term_t){ aimer_slot[LIT], BRIDGE_READ, BRIDGE_AND, 0 };
    moved = BRIDGE_ADD_SYSTEM_RUN(BRIDGE_IDLE_RUN, BRIDGE_RUN_EXCLUSIVE,
        "move", "present", move, 2, changes, TYPES, nullptr, 0);
    end[0] = (bridge_term_t){ aimer_slot[LINK], BRIDGE_READ, BRIDGE_AND, 0 };
    end[1] = (bridge_term_t){ aimer_slot[LIT], BRIDGE_WRITE,
        BRIDGE_TARGET_AND, 0 };
    aimer_ended = BRIDGE_ADD_SYSTEM_RUN(BRIDGE_IDLE_RUN,
        BRIDGE_RUN_EXCLUSIVE, "end", "present", end, 2, changes, TYPES,
        &moved, 1);
}

/* Writes the pad of the first row, then moves it to a table off its walk. */
BRIDGE_EXPORT(move) int move(void)
{
    uint64_t id;

    if (!bridge_get_span_count(moved))
        return (0);
    id = bridge_get_entity(bridge_get_span_table(bridge_get_span(moved, 0)),
        0);
    aimer_press(id);
    bridge_detach(id, aimer_slot[LIT]);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "press", (uint32_t)id,
        bridge_get_entity_table(bridge_get_location(id)));
    return (0);
}

BRIDGE_EXPORT(end) int end(void)
{
    uint64_t id;
    uint64_t at;

    while (bridge_get_span_count(aimer_ended)) {
        id = bridge_get_listed(aimer_ended, 0);
        at = bridge_get_location(id);
        aimer_flip(BRIDGE_GET(link_t, to, aimer_slot[LINK],
            bridge_get_entity_table(at), bridge_get_entity_row(at)));
        bridge_destroy(id);
    }
    return (0);
}
