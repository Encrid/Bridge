/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wrong.h"

void wrong_system_old_layout(void)
{
    bridge_system_statement_t s = wrong_state_system();

    bridge_add_system(bridge_put(&s.name, WRONG_OLD_SYSTEM));
}

void wrong_declare_old_layout(void)
{
    bridge_declaration_t d = wrong_state_type();

    bridge_declare(bridge_put(&d.name, WRONG_OLD_DECLARATION));
}

void wrong_observe_old_layout(void)
{
    bridge_observer_statement_t o = wrong_state_observer();

    bridge_observe(bridge_put(&o.name, WRONG_OLD_OBSERVER));
}

void wrong_find_old_layout(void)
{
    uint32_t old[5] = { bridge_put("game:Odd", 8), 8, 0, 0, 0 };

    bridge_find(bridge_put(old, sizeof(old)));
}

void wrong_system_cut(void)
{
    uint32_t at = BRIDGE_HEADER(scratch) + BRIDGE_HEADER(scratch_len) - 4;

    acc_set_own_32(at, sizeof(bridge_system_statement_t));
    bridge_add_system(at);
}
