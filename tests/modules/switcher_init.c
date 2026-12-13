/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "switcher.h"

BRIDGE_SCHEMA_STRUCT_DESC(switch_t, SWITCH_FIELDS);

uint32_t switch_mark;
uint32_t switch_frame;
uint32_t switch_push_q;
uint32_t switch_watch_q;
uint32_t switch_hear_q;

BRIDGE_EXPORT(solo) int solo(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "solo", switch_frame, 0);
    return (0);
}

int switch_declare(void)
{
    bridge_term_t t = { 0, BRIDGE_WRITE, BRIDGE_AND, 0 };

    switch_mark = BRIDGE_COMPONENT("sw:Mark", switch_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    t.slot = switch_mark;
    (void)BRIDGE_ADD_SYSTEM("make", "update", nullptr, 0, &switch_mark, 1,
        nullptr, 0);
    switch_push_q = BRIDGE_ADD_SYSTEM("push", "update", &t, 1, nullptr, 0,
        nullptr, 0);
    t = (bridge_term_t){ switch_mark, BRIDGE_READ, BRIDGE_CHANGED, 0 };
    switch_watch_q = BRIDGE_ADD_SYSTEM("watch", "present", &t, 1, nullptr, 0,
        nullptr, 0);
    t.oper = BRIDGE_AND;
    switch_hear_q = BRIDGE_OBSERVER("hear", BRIDGE_ON_ATTACH, &t, 1, nullptr,
        0, nullptr, 0);
    (void)BRIDGE_ADD_SYSTEM_RUN(BRIDGE_IDLE_RUN, BRIDGE_RUN_EXCLUSIVE, "solo",
        "present", nullptr, 0, nullptr, 0, &switch_watch_q, 1);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    switch_frame = 0;
    return (switch_declare());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    switch_frame = 100;
    return (switch_declare());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
