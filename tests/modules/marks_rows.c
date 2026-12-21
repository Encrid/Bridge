/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "marks.h"

static uint32_t stray_q;

static uint32_t access_of(enum marks_type type)
{
    uint32_t row = BRIDGE_HEADER(access);

    if (!row)
        return (9);
    return (acc_get_own_32(row + marks_slot[type]) & 0xffu);
}

BRIDGE_EXPORT(rows) int rows(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "rows: A, B", access_of(MARKS_A),
        access_of(MARKS_B));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "rows: T, G", access_of(MARKS_T),
        access_of(MARKS_G));
    return (0);
}

BRIDGE_EXPORT(heard) int heard(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "heard: A, B", access_of(MARKS_A),
        access_of(MARKS_B));
    return (0);
}

BRIDGE_EXPORT(stray) int stray(void)
{
    uint32_t span = bridge_get_span(stray_q, 0);
    uint64_t id = bridge_get_entity(bridge_get_span_table(span), 0);
    uint32_t cells = acc_get_own_32(BRIDGE_HEADER(kept)
        + marks_slot[MARKS_G] * 4u);

    test_get_table()->shared_base[cells + 4u * (uint32_t)id] ^= 1;
    BRIDGE_LOG(BRIDGE_LOG_INFO, "stray: wrote", (uint32_t)id, 0);
    return (0);
}

void marks_add_rows(void)
{
    bridge_term_t t[3] = {
        { marks_slot[MARKS_A], BRIDGE_READ, BRIDGE_AND, 0 },
        { marks_slot[MARKS_B], BRIDGE_READ, MARKS_B_OPER, 0 },
        { marks_slot[MARKS_T], MARKS_T_ACCESS, BRIDGE_OPTIONAL, 0 } };

    (void)BRIDGE_ADD_SYSTEM("rows", "rows", t, 3, nullptr, 0, nullptr, 0);
    t[1] = (bridge_term_t){ marks_slot[MARKS_G], MARKS_STRAY_ACCESS,
        BRIDGE_OPTIONAL, 0 };
    stray_q = BRIDGE_ADD_SYSTEM("stray", "stray", t, 2, nullptr, 0, nullptr,
        0);
    t[0].access = MARKS_OBS_ACCESS;
    (void)BRIDGE_OBSERVER("heard", BRIDGE_ON_ENTER, t, 1, nullptr, 0,
        nullptr, 0);
}
