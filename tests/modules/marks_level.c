/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "marks.h"

#ifdef MARKS_LEVEL
    #ifdef MARKS_LEVEL_WRITE
        #define LEVEL_ACCESS BRIDGE_WRITE
    #else
        #define LEVEL_ACCESS BRIDGE_READ
    #endif

static uint32_t flip_q;
static uint32_t look_q;

BRIDGE_EXPORT(flipin) int flipin(void)
{
    marks_flip(flip_q);
    return (0);
}

BRIDGE_EXPORT(walkin) int walkin(void)
{
    marks_walk(look_q);
    return (0);
}

void marks_add_level(void)
{
    bridge_term_t t = { marks_slot[MARKS_T], LEVEL_ACCESS, BRIDGE_AND, 0 };

    flip_q = BRIDGE_ADD_SYSTEM("flipin", "level", &t, 1, nullptr, 0, nullptr,
        0);
    t.access = BRIDGE_READ;
    look_q = BRIDGE_ADD_SYSTEM("walkin", "level", &t, 1, nullptr, 0, &flip_q,
        1);
}
#endif
