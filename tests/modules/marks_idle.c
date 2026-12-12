/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "marks.h"

BRIDGE_EXPORT(idlefail) int idlefail(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "idlefail: ran", 0, 0);
    return (1);
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}

void marks_add_idle(void)
{
    bridge_term_t t = { marks_slot[MARKS_B], BRIDGE_WRITE, BRIDGE_AND, 0 };

    (void)BRIDGE_ADD_SYSTEM_AS(BRIDGE_IDLE_SKIP, "idlefail", "idlefail", &t,
        1, nullptr, 0, nullptr, 0);
}
