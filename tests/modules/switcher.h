/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_SWITCHER_H
    #define TEST_SWITCHER_H

    #include "bridge_schema.h"
    #include "test_offsets.h"

    #define SWITCH_FIELDS { int32_t n; }

BRIDGE_SCHEMA_STRUCT_TYPE(switch_t, SWITCH_FIELDS);

extern uint32_t switch_mark;
extern uint32_t switch_frame;
extern uint32_t switch_push_q;
extern uint32_t switch_watch_q;
extern uint32_t switch_hear_q;

int switch_declare(void);
BRIDGE_EXPORT(init) int init(void);
BRIDGE_EXPORT(reload) int reload(void);
BRIDGE_EXPORT(shutdown) int shutdown(void);

#endif
