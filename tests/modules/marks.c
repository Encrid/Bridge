/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "marks.h"

#if defined(MARKS_SINGLE)
    #define MARKS_G_KEPT BRIDGE_SINGLETON
#else
    #define MARKS_G_KEPT BRIDGE_DIRECT_INDEXED
#endif

uint32_t marks_slot[MARKS_TYPES];

void marks_say_spans(const char *what, uint32_t len, uint32_t query)
{
    uint32_t rows = 0;

    for (uint32_t s = 0; s < bridge_get_span_count(query); s++)
        rows += bridge_get_rows(bridge_get_span(query, s));
    bridge_log(BRIDGE_LOG_INFO, &(bridge_line_t){ what, len,
        bridge_get_span_count(query), rows });
}

static int register_all(void)
{
    marks_slot[MARKS_A] = BRIDGE_COMPONENT("mark:A", marks_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    marks_slot[MARKS_B] = BRIDGE_COMPONENT("mark:B", marks_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    marks_slot[MARKS_T] = BRIDGE_COMPONENT("mark:T", marks_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE);
    marks_slot[MARKS_G] = BRIDGE_COMPONENT("mark:G", marks_t, BRIDGE_DELETE,
        MARKS_G_KEPT);
    marks_add_see();
    marks_add_write();
    marks_add_idle();
    marks_add_rows();
    marks_add_raw();
    marks_add_kept();
    marks_add_order();
    marks_add_now();
#ifdef MARKS_LEVEL
    marks_add_level();
#endif
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    return (register_all());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (register_all());
}
