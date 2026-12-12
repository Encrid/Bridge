/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "marks.h"

#if defined(MARKS_SINGLE) || defined(MARKS_DIRECT)
constexpr enum marks_type SEE_SECOND = MARKS_G;
#else
constexpr enum marks_type SEE_SECOND = MARKS_B;
#endif

static uint32_t see_q;
static uint32_t seet_q;
static uint32_t see2_q;
static uint32_t skip_q;

BRIDGE_EXPORT(see) int see(void)
{
    marks_say_spans("see: spans, rows", 16, see_q);
    return (0);
}

BRIDGE_EXPORT(seet) int seet(void)
{
    marks_say_spans("seet: spans, rows", 17, seet_q);
    return (0);
}

BRIDGE_EXPORT(see2) int see2(void)
{
    marks_say_spans("see2: spans, rows", 17, see2_q);
    return (0);
}

BRIDGE_EXPORT(skip) int skip(void)
{
    marks_say_spans("skip: spans, rows", 17, skip_q);
    return (0);
}

void marks_add_see(void)
{
    bridge_term_t t[2] = {
        { marks_slot[MARKS_A], BRIDGE_READ, BRIDGE_CHANGED, 0 },
        { marks_slot[SEE_SECOND], BRIDGE_READ, BRIDGE_CHANGED, 0 } };

    see_q = BRIDGE_ADD_SYSTEM("see", "see", t, 1, nullptr, 0, nullptr, 0);
    see2_q = BRIDGE_ADD_SYSTEM("see2", "see2", t, 2, nullptr, 0, nullptr, 0);
    skip_q = BRIDGE_ADD_SYSTEM_AS(BRIDGE_IDLE_SKIP, "skip", "skip", t, 1,
        nullptr, 0, nullptr, 0);
    t[0].slot = marks_slot[MARKS_T];
    seet_q = BRIDGE_ADD_SYSTEM("seet", "seet", t, 1, nullptr, 0, nullptr, 0);
}
