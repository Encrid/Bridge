/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "ents.h"

static uint32_t get_table(enum ents_name at)
{
    return (bridge_get_entity_table(bridge_get_location(ents_ids[at])));
}

static bool names_first(enum ents_name at)
{
    uint64_t e = bridge_get_location(ents_ids[at]);
    uint32_t table = bridge_get_entity_table(e);

    if (!bridge_is_alive(ents_ids[at])
        || !bridge_has_column(ents_slot[PEER], table))
        return (false);
    return (acc_get_64(ents_slot[PEER], table, bridge_get_entity_row(e), 0)
        == ents_ids[C0]);
}

static void say_copies(void)
{
    uint32_t alive = 0;
    uint32_t first = 0;

    for (uint32_t i = C0; i <= C2; i++) {
        alive += (uint32_t)bridge_is_alive(ents_ids[i]);
        first += (uint32_t)names_first((enum ents_name)i);
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "copies first", alive, first);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "husk copy alive table",
        (uint32_t)bridge_is_alive(ents_ids[CK]), get_table(CK));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "copy one hp",
        (uint32_t)bridge_has_column(ents_slot[ONE], get_table(C0)),
        (uint32_t)bridge_has_column(ents_slot[BODY], get_table(C0)));
}

BRIDGE_EXPORT(look) int look(void)
{
    if (ents_frame == 3)
        say_copies();
    return (0);
}
