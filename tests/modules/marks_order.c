/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "marks.h"

static uint32_t pre_q;
static uint32_t post_q;

BRIDGE_EXPORT(pre) int pre(void)
{
    marks_say_spans("pre: spans, rows", 16, pre_q);
    return (0);
}

BRIDGE_EXPORT(wa) int wa(void)
{
    return (0);
}

BRIDGE_EXPORT(post) int post(void)
{
    marks_say_spans("post: spans, rows", 17, post_q);
    return (0);
}

void marks_add_order(void)
{
    bridge_term_t see = { marks_slot[MARKS_A], BRIDGE_READ, BRIDGE_CHANGED,
        0 };
    bridge_term_t write[2] = {
        { marks_slot[MARKS_A], BRIDGE_WRITE, BRIDGE_AND, 0 },
        { marks_slot[MARKS_B], BRIDGE_READ, BRIDGE_AND, 0 } };
    uint32_t before;

    pre_q = BRIDGE_ADD_SYSTEM("pre", "frame", &see, 1, nullptr, 0, nullptr,
        0);
    before = BRIDGE_ADD_SYSTEM_AS(BRIDGE_IDLE_SKIP, "wa", "frame", write, 2,
        nullptr, 0, &pre_q, 1);
    post_q = BRIDGE_ADD_SYSTEM("post", "frame", &see, 1, nullptr, 0, &before,
        1);
}
