/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/*
** r <kind> <place> <answers>: a system of kind 0, an observer of kind 1, or
** of kind 2 one of enum planned_actor.
*/
void planned_add_answers(const test_api_t *api, planned_line_t *l)
{
    const uint32_t kind = planned_read_number(l) % 3;
    const uint32_t place = planned_read_number(l)
        + (kind == 1 ? PLANNED_WATCHES : 0);
    planned_turns_t *t = &planned.turns[kind != 0][place % PLANNED_ACTORS];

    (void)api;
    t->count = planned_read_list(l, t->answers, PLANNED_TURNS);
    t->run = 0;
}

/*
** What the next run of a system or an observer does, by its plan: 0 is no
** more, 1 answers 3, 2 BRIDGE_END, 3 BRIDGE_AGAIN, 4 makes 2 calls that
** Bridge refuses and then answers BRIDGE_END, 5 traps, 6 answers -5, and 7
** attaches the first type of the plan, which it did not state as a change.
*/
int planned_answer(const test_api_t *api, uint32_t kind, uint32_t k)
{
    static const int ANSWERS[8] = { 0, 3, BRIDGE_END, BRIDGE_AGAIN,
        BRIDGE_END, 0, -5, 0 };
    planned_turns_t *t = &planned.turns[kind][k];
    uint32_t what;

    if (!t->count)
        return (0);
    what = t->answers[t->run % t->count] % 8;
    t->run++;
    if (what == 4) {
        api->detach(api, planned.made[0], 77);
        api->detach(api, planned.made[0], 78);
    }
    if (what == 7)
        api->attach(api, planned.made[0], planned.types[0],
            (uint32_t)BRIDGE_ZEROED);
    if (what == 5)
        api->trap(api);
    return (ANSWERS[what]);
}
