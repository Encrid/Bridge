/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "marks.h"

static uint32_t flip_q;
static uint32_t look_q;

BRIDGE_EXPORT(writeb) int writeb(void)
{
    return (0);
}

BRIDGE_EXPORT(flip) int flip(void)
{
    uint32_t span;

    for (uint32_t s = 0; s < bridge_get_span_count(flip_q); s++) {
        span = bridge_get_span(flip_q, s);
        for (uint32_t r = 0; r < bridge_get_rows(span); r++)
            bridge_set_toggle(marks_slot[MARKS_T],
                bridge_get_span_table(span), r, 0);
    }
    return (0);
}

BRIDGE_EXPORT(look) int look(void)
{
    marks_say_spans("look: spans, rows", 17, look_q);
    return (0);
}

BRIDGE_EXPORT(idlet) int idlet(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "idlet: ran", 0, 0);
    return (0);
}

void marks_add_write(void)
{
    bridge_term_t t = { marks_slot[MARKS_B], BRIDGE_WRITE, BRIDGE_AND, 0 };

    (void)BRIDGE_ADD_SYSTEM("writeb", "writeb", &t, 1, nullptr, 0, nullptr,
        0);
    t.slot = marks_slot[MARKS_T];
    flip_q = BRIDGE_ADD_SYSTEM("flip", "flip", &t, 1, nullptr, 0, nullptr, 0);
    t.access = BRIDGE_READ;
    look_q = BRIDGE_ADD_SYSTEM("look", "look", &t, 1, nullptr, 0, nullptr, 0);
    (void)BRIDGE_ADD_SYSTEM_AS(BRIDGE_IDLE_SKIP, "idlet", "idlet", &t, 1,
        nullptr, 0, nullptr, 0);
}
