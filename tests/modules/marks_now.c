/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "marks.h"

#if defined(MARKS_X_SHARED)
constexpr uint32_t XAT_RUN = BRIDGE_RUN_SHARED;
#else
constexpr uint32_t XAT_RUN = BRIDGE_RUN_EXCLUSIVE;
#endif

static uint32_t self_q;
static uint32_t xat_q;
static uint32_t xsee_q;
static uint32_t xat_calls;
static uint64_t xat_target;

BRIDGE_EXPORT(self) int self(void)
{
    marks_say_spans("self: spans, rows", 17, self_q);
    return (0);
}

static void find_target(void)
{
    uint32_t table;

    for (uint32_t s = 0; s < bridge_get_span_count(xat_q); s++) {
        table = bridge_get_span_table(bridge_get_span(xat_q, s));
        if (bridge_has_column(marks_slot[MARKS_B], table))
            xat_target = bridge_get_entity(table, 0);
    }
}

BRIDGE_EXPORT(xat) int xat(void)
{
    xat_calls++;
    marks_say_spans("xat: before, spans, rows", 24, xat_q);
    if (xat_calls == 1)
        find_target();
    if (xat_calls != 2)
        return (0);
    BRIDGE_ATTACH(xat_target, marks_slot[MARKS_A], ((marks_t){ 7 }));
    marks_say_spans("xat: after, spans, rows", 23, xat_q);
    return (0);
}

BRIDGE_EXPORT(xsee) int xsee(void)
{
    marks_say_spans("xsee: spans, rows", 17, xsee_q);
    return (0);
}

void marks_add_now(void)
{
    bridge_term_t t = { marks_slot[MARKS_A], BRIDGE_WRITE, BRIDGE_CHANGED,
        0 };

    xat_calls = 0;
    self_q = BRIDGE_ADD_SYSTEM("self", "self", &t, 1, nullptr, 0, nullptr,
        0);
    t.access = BRIDGE_READ;
    xat_q = BRIDGE_ADD_SYSTEM_RUN(BRIDGE_IDLE_RUN, XAT_RUN, "xat", "xat", &t,
        1, &marks_slot[MARKS_A], 1, nullptr, 0);
    xsee_q = BRIDGE_ADD_SYSTEM("xsee", "xat", &t, 1, nullptr, 0, &xat_q, 1);
}
