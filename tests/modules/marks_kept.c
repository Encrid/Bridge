/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "marks.h"

#if defined(MARKS_TAG)
    #define MARKS_DECLARE_Z() \
        BRIDGE_DECLARE_TAG("mark:Z", BRIDGE_DELETE, BRIDGE_TABLE)
#else
    #define MARKS_DECLARE_Z() 0u
#endif

static uint32_t kept_q;
static uint32_t kept_z;
static uint32_t orsee_q;

static uint32_t get_base(uint32_t table, uint32_t slot)
{
    return (acc_get_own_32(BRIDGE_HEADER(column_base)
        + (table * BRIDGE_HEADER(types) + slot) * 4u));
}

static void say_two(const char *what, uint32_t len, uint32_t a, uint32_t b)
{
    bridge_log(BRIDGE_LOG_INFO, &(bridge_line_t){ what, len, a, b });
}

static void say_span(uint32_t span)
{
    uint32_t table = bridge_get_span_table(span);
    uint32_t t = get_base(table, marks_slot[MARKS_T]);
    uint32_t z = kept_z ? get_base(table, kept_z) : 0;

    say_two("kept: rows, B", 13, bridge_get_rows(span),
        get_base(table, marks_slot[MARKS_B]));
    say_two("kept: T, Z", 10, t, z);
    say_two("kept: on, bits", 14, acc_get_shared_32(t - 12u),
        acc_get_shared_32(t - 16u));
}

BRIDGE_EXPORT(kept) int kept(void)
{
    for (uint32_t s = 0; s < bridge_get_span_count(kept_q); s++)
        say_span(bridge_get_span(kept_q, s));
    return (0);
}

BRIDGE_EXPORT(orsee) int orsee(void)
{
    marks_say_spans("orsee: spans, rows", 18, orsee_q);
    return (0);
}

void marks_add_kept(void)
{
    bridge_term_t t[3] = {
        { marks_slot[MARKS_B], BRIDGE_READ, BRIDGE_OR, 0 },
        { marks_slot[MARKS_T], BRIDGE_READ, BRIDGE_OR, 0 },
        { marks_slot[MARKS_A], BRIDGE_READ, BRIDGE_CHANGED, 0 } };

    kept_z = MARKS_DECLARE_Z();
    kept_q = BRIDGE_ADD_SYSTEM("kept", "kept", t, 2, nullptr, 0, nullptr, 0);
    orsee_q = BRIDGE_ADD_SYSTEM("orsee", "orsee", t, 3, nullptr, 0, nullptr,
        0);
}
